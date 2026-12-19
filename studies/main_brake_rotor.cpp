#include "fea.hpp"
#include "gmsh_io.hpp"
#include "loads_3d.hpp"
#include "thermal_3d.hpp"
#include "vtk_export.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <vector>

// ==========================================================================
// 3D F1 / SUPERCAR VENTED & CROSS-DRILLED BRAKE ROTOR (Cast Iron, T10)
// Transient Thermal: 3.0 s hard braking (200 mph -> 50 mph, 260 kW peak)
//                    with internal radial vane convection & surface radiation
// Structural: Coupled peak thermal shock + centrifugal spin (270 rad/s)
//             + 7.5 kN caliper tangential braking drag
// ==========================================================================

int main(int argc, char* argv[]) {
    std::string msh_path = (argc > 1) ? argv[1] : "cad/brake_rotor.msh";
    std::cout << "=== CrucibleFEA: F1 Vented & Cross-Drilled Brake Rotor (T10) ===" << std::endl;

    Mesh m = gmsh_io::load_msh(msh_path);
    // High-Carbon Gray Cast Iron (G3000)
    m.mat = { 115.0e9, 0.26, 7200.0, 0.01, 11.5e-6, 50.0, 460.0 };
    m.T_ref = 300.0;
    const double sigma_yield = 320.0e6;

    std::cout << "Loaded Gmsh T10 mesh: " << m.num_nodes() << " nodes, "
              << m.num_tet10s() << " T10 elements, " << m.num_dofs() << " DOFs" << std::endl;

    // Extract exterior T6 faces oriented outward from solid
    std::map<std::array<int, 3>, int> face_tet_count;
    std::map<std::array<int, 3>, int> face_owner_tet;
    const int tet_face_corners[4][3] = {
        {0, 2, 1}, {0, 1, 3}, {1, 2, 3}, {2, 0, 3}
    };
    for (int e = 0; e < m.num_tet10s(); ++e) {
        const auto& elem = m.tet10_elements[e];
        for (int f = 0; f < 4; ++f) {
            std::array<int, 3> key = {
                elem[tet_face_corners[f][0]],
                elem[tet_face_corners[f][1]],
                elem[tet_face_corners[f][2]]
            };
            std::sort(key.begin(), key.end());
            face_tet_count[key] += 1;
            face_owner_tet[key] = e;
        }
    }

    std::vector<std::vector<int>> track_faces;
    std::vector<std::vector<int>> cooling_faces;
    std::vector<std::vector<int>> caliper_faces;
    std::vector<std::vector<int>> all_rad_faces;

    for (auto face : m.surface_sets.at("boundary_faces")) {
        if (face.size() < 6) continue;
        std::array<int, 3> key = { face[0], face[1], face[2] };
        std::sort(key.begin(), key.end());
        if (face_tet_count[key] != 1) continue;

        int owner = face_owner_tet[key];
        const auto& elem = m.tet10_elements[owner];
        Node tet_c{0.0, 0.0, 0.0};
        for (int k = 0; k < 4; ++k) {
            tet_c.x += 0.25 * m.nodes[elem[k]].x;
            tet_c.y += 0.25 * m.nodes[elem[k]].y;
            tet_c.z += 0.25 * m.nodes[elem[k]].z;
        }

        Node pos;
        std::array<double, 3> n_hat;
        double j_area = 0.0;
        std::vector<double> N;
        loads_3d::eval_face_geometry(m, face, 1.0 / 3.0, 1.0 / 3.0, N, pos, n_hat, j_area);
        double dot_out = n_hat[0] * (pos.x - tet_c.x) +
                         n_hat[1] * (pos.y - tet_c.y) +
                         n_hat[2] * (pos.z - tet_c.z);
        if (dot_out < 0.0) {
            std::swap(face[1], face[2]);
            std::swap(face[3], face[5]);
        }

        double r = std::hypot(pos.x, pos.y);
        if (r >= 0.112 && r <= 0.173 && (std::abs(pos.z) < 3e-4 || std::abs(pos.z - 0.028) < 3e-4)) {
            track_faces.push_back(face);
            all_rad_faces.push_back(face);
            double ang = std::atan2(pos.y, pos.x);
            if (std::abs(ang) <= 0.39) {
                caliper_faces.push_back(face);
            }
        } else if (r > 0.100) {
            cooling_faces.push_back(face);
            all_rad_faces.push_back(face);
        }
    }

    auto integrate_area = [&](const std::vector<std::vector<int>>& faces) {
        double gu[6], gv[6], gw[6];
        loads_3d::TriGauss6::points(gu, gv, gw);
        std::vector<double> N;
        double area = 0.0;
        for (const auto& face : faces) {
            for (int g = 0; g < loads_3d::TriGauss6::NGP; ++g) {
                Node pos;
                std::array<double, 3> n_hat;
                double j_area = 0.0;
                loads_3d::eval_face_geometry(m, face, gu[g], gv[g], N, pos, n_hat, j_area);
                area += j_area * gw[g];
            }
        }
        return area;
    };

    double A_track = integrate_area(track_faces);
    double A_caliper = integrate_area(caliper_faces);
    std::cout << "Faces: track=" << track_faces.size() << " (A=" << A_track * 1e4 << " cm^2), "
              << "cooling=" << cooling_faces.size()
              << ", caliper=" << caliper_faces.size() << std::endl;

    // ------------------------------------------------------------------
    // Step 1: 3-Second Transient Hard Braking Thermal Shock
    // ------------------------------------------------------------------
    const double P0_w = 260000.0;
    const double q0 = P0_w / std::max(1e-9, A_track);

    thermal_3d::TransientThermal3DConfig tcfg;
    tcfg.dt = 0.30;
    tcfg.num_steps = 10;
    tcfg.theta = 1.0;
    tcfg.initial_T = 300.0;

    auto load_scale = [](double t) {
        return std::max(0.25, 1.0 - 0.75 * (t / 3.0));
    };

    auto tres = thermal_3d::solve_transient_thermal_3d(
        m,
        {},
        {{ track_faces, q0 }},
        {{ cooling_faces, 180.0, 300.0 }},
        {{ all_rad_faces, 0.65, 300.0 }},
        tcfg,
        load_scale);
    if (!tres.success) {
        std::cerr << "Transient thermal 3D solve failed\n";
        return 1;
    }

    std::vector<int> track_nodes, hat_nodes;
    for (int i = 0; i < m.num_nodes(); ++i) {
        double r = std::hypot(m.nodes[i].x, m.nodes[i].y);
        if (r >= 0.112 && r <= 0.173 && (std::abs(m.nodes[i].z) < 3e-4 || std::abs(m.nodes[i].z - 0.028) < 3e-4)) {
            track_nodes.push_back(i);
        }
        if (m.nodes[i].z < -0.0175) {
            hat_nodes.push_back(i);
        }
    }

    // ------------------------------------------------------------------
    // Step 2: Coupled Peak Thermal Shock + Centrifugal Spin + Caliper Drag
    // ------------------------------------------------------------------
    m.temperature = tres.final_temperature;
    for (int nid : hat_nodes) {
        m.dirichlet.push_back({nid, 0, 0.0});
        m.dirichlet.push_back({nid, 1, 0.0});
        m.dirichlet.push_back({nid, 2, 0.0});
    }

    const double omega = 270.0;
    const double w2 = omega * omega;
    loads_3d::apply_body_force(m, [w2](const Node& pos) {
        return std::array<double, 3>{ w2 * pos.x, w2 * pos.y, 0.0 };
    });

    const double F_drag = 7500.0;
    const double tau_drag = F_drag / std::max(1e-9, A_caliper);
    {
        double gu[6], gv[6], gw[6];
        loads_3d::TriGauss6::points(gu, gv, gw);
        std::vector<double> N;
        for (const auto& face : caliper_faces) {
            const int nfn = static_cast<int>(face.size());
            std::vector<std::array<double, 3>> nodal_f(nfn, {0.0, 0.0, 0.0});
            for (int g = 0; g < loads_3d::TriGauss6::NGP; ++g) {
                Node pos;
                std::array<double, 3> n_hat;
                double j_area = 0.0;
                loads_3d::eval_face_geometry(m, face, gu[g], gv[g], N, pos, n_hat, j_area);
                double r = std::hypot(pos.x, pos.y);
                double tx = (r > 1e-12) ? (-tau_drag * pos.y / r) : 0.0;
                double ty = (r > 1e-12) ? ( tau_drag * pos.x / r) : 0.0;
                double w_area = j_area * gw[g];
                for (int i = 0; i < nfn; ++i) {
                    nodal_f[i][0] += N[i] * tx * w_area;
                    nodal_f[i][1] += N[i] * ty * w_area;
                }
            }
            for (int i = 0; i < nfn; ++i) {
                if (std::abs(nodal_f[i][0]) > 0.0) m.neumann.push_back({face[i], 0, nodal_f[i][0]});
                if (std::abs(nodal_f[i][1]) > 0.0) m.neumann.push_back({face[i], 1, nodal_f[i][1]});
            }
        }
    }

    fea::SolverConfig cfg;
    cfg.solver = has_eigen_backend() ? LinearSolverType::EIGEN_LDLT : LinearSolverType::CG;
    cfg.bc_mode = BCEnforcement::ELIMINATION;
    cfg.verbose = true;
    auto sres = fea::solve(m, cfg);

    // ------------------------------------------------------------------
    // Step 3: KPIs & Export
    // ------------------------------------------------------------------
    double T_track_max_c = -1e9, T_hat_avg_c = 0.0;
    for (int nid : track_nodes) T_track_max_c = std::max(T_track_max_c, m.temperature[nid] - 273.15);
    for (int nid : hat_nodes) T_hat_avg_c += (m.temperature[nid] - 273.15);
    T_hat_avg_c /= std::max<size_t>(1, hat_nodes.size());

    double max_disp = 0.0, max_vm = 0.0;
    for (int i = 0; i < m.num_nodes(); ++i) {
        double ux = sres.displacement[m.dof_index(i, 0)];
        double uy = sres.displacement[m.dof_index(i, 1)];
        double uz = sres.displacement[m.dof_index(i, 2)];
        max_disp = std::max(max_disp, std::sqrt(ux * ux + uy * uy + uz * uz));
    }
    for (const auto& st : sres.stresses) {
        max_vm = std::max(max_vm, st.von_mises);
    }
    double fos = sigma_yield / std::max(1.0, max_vm);

    std::cout << "\n--- F1 Brake Rotor Summary ---" << std::endl;
    std::cout << "3s Braking Peak Track Temp: " << T_track_max_c << " C, Hub Hat Avg: " << T_hat_avg_c << " C" << std::endl;
    std::cout << "Peak Von Mises (Thermal + 270 rad/s Spin + Drag): " << max_vm / 1e6
              << " MPa (FoS=" << fos << ")" << std::endl;
    std::cout << "Max displacement: " << max_disp * 1e3 << " mm" << std::endl;

    std::string outdir = "output/brake_rotor/simulations";
    std::filesystem::create_directories(outdir);
    vtk_export::write_vtu(outdir + "/result.vtu", m, sres.displacement, sres.stresses, m.temperature);

    {
        std::ofstream f(outdir + "/transient_temp.json");
        f << std::setprecision(5) << "{\n  \"times_s\": [";
        for (size_t s = 0; s < tres.times.size(); ++s) {
            f << tres.times[s] << (s + 1 < tres.times.size() ? ", " : "");
        }
        f << "],\n  \"track_max_c\": [";
        for (size_t s = 0; s < tres.history.size(); ++s) {
            double tmax = -1e9;
            for (int nid : track_nodes) tmax = std::max(tmax, tres.history[s][nid] - 273.15);
            f << tmax << (s + 1 < tres.history.size() ? ", " : "");
        }
        f << "],\n  \"hat_avg_c\": [";
        for (size_t s = 0; s < tres.history.size(); ++s) {
            double tavg = 0.0;
            for (int nid : hat_nodes) tavg += (tres.history[s][nid] - 273.15);
            tavg /= std::max<size_t>(1, hat_nodes.size());
            f << tavg << (s + 1 < tres.history.size() ? ", " : "");
        }
        f << "]\n}\n";
    }

    {
        std::ofstream f(outdir + "/meta.json");
        f << std::setprecision(6)
          << "{\n"
          << "  \"case\": \"brake_rotor\",\n"
          << "  \"nodes\": " << m.num_nodes() << ",\n"
          << "  \"elements\": " << m.num_tet10s() << ",\n"
          << "  \"dof\": " << m.num_dofs() << ",\n"
          << "  \"T_track_max_c\": " << T_track_max_c << ",\n"
          << "  \"T_hat_avg_c\": " << T_hat_avg_c << ",\n"
          << "  \"braking_power_kw\": " << P0_w / 1e3 << ",\n"
          << "  \"omega_rad_s\": " << omega << ",\n"
          << "  \"max_disp_mm\": " << max_disp * 1e3 << ",\n"
          << "  \"max_von_mises_mpa\": " << max_vm / 1e6 << ",\n"
          << "  \"fos\": " << fos << ",\n"
          << "  \"solve_time_ms\": " << sres.solve_time_ms << "\n"
          << "}\n";
    }

    return 0;
}
