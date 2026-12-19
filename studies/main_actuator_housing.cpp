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
// 3D HUMANOID / QUADRUPED ACTUATOR OUTPUT CARRIER & FLEX-HOUSING (7075-T6, T10)
// Thermal: 85 W stator waste heat on stator bore + 45 W/m^2K outer fin convection
//          + 180 W/m^2K rear flange conduction sink
// Structural: 4.5 kN cosine radial bearing load + 120 N*m peak reaction torque
//             + coupled thermoelastic strain
// KPIs: Bearing-bore diametral ovalization (um), peak temp (C), FoS
// ==========================================================================

int main(int argc, char* argv[]) {
    std::string msh_path = (argc > 1) ? argv[1] : "cad/actuator_housing.msh";
    std::cout << "=== CrucibleFEA: Robotics Actuator Output Housing (7075-T6, T10) ===" << std::endl;

    Mesh m = gmsh_io::load_msh(msh_path);
    // 7075-T6 Aluminum
    m.mat = { 71.7e9, 0.33, 2810.0, 0.01, 23.6e-6, 130.0, 960.0 };
    m.T_ref = 298.15;
    const double sigma_yield = 503.0e6;

    std::cout << "Loaded Gmsh T10 mesh: " << m.num_nodes() << " nodes, "
              << m.num_tet10s() << " T10 elements, " << m.num_dofs() << " DOFs" << std::endl;

    // Extract exterior T6 faces and orient outward from solid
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

    std::vector<std::vector<int>> stator_faces;
    std::vector<std::vector<int>> bearing_faces;
    std::vector<std::vector<int>> flange_back_faces;
    std::vector<std::vector<int>> outer_conv_faces;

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
        if (std::abs(r - 0.044) < 5e-4 && pos.z > 0.0085 && pos.z < 0.0355) {
            stator_faces.push_back(face);
        } else if (std::abs(r - 0.026) < 5e-4 && pos.z > 0.0002 && pos.z < 0.0118) {
            bearing_faces.push_back(face);
        } else if (std::abs(pos.z - 0.036) < 2e-4 && r > 0.0445) {
            flange_back_faces.push_back(face);
        } else if (r > 0.048 && pos.z < 0.0358) {
            outer_conv_faces.push_back(face);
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

    double A_stator = integrate_area(stator_faces);
    double A_bearing = integrate_area(bearing_faces);
    std::cout << "Faces: stator=" << stator_faces.size() << " (A=" << A_stator * 1e4 << " cm^2), "
              << "bearing=" << bearing_faces.size() << " (A=" << A_bearing * 1e4 << " cm^2), "
              << "flange_back=" << flange_back_faces.size() << ", "
              << "outer_conv=" << outer_conv_faces.size() << std::endl;

    // ------------------------------------------------------------------
    // Step 1: 3D Steady-State Thermal Solve (85 W stator waste heat)
    // ------------------------------------------------------------------
    const double Q_stator_w = 85.0;
    const double q_stator = Q_stator_w / std::max(1e-9, A_stator);
    auto tres = thermal_3d::solve_thermal_3d(
        m,
        {},
        {{ stator_faces, q_stator }},
        {{ outer_conv_faces, 45.0, 298.15 }, { flange_back_faces, 180.0, 303.15 }});
    if (!tres.success) {
        std::cerr << "Thermal 3D solve failed\n";
        return 1;
    }
    m.temperature = tres.temperature;

    // ------------------------------------------------------------------
    // Step 2: 3D Coupled Thermo-Mechanical Solve
    // ------------------------------------------------------------------
    for (int i = 0; i < m.num_nodes(); ++i) {
        double r = std::hypot(m.nodes[i].x, m.nodes[i].y);
        if (m.nodes[i].z > 0.0358 && r > 0.051) {
            m.dirichlet.push_back({i, 0, 0.0});
            m.dirichlet.push_back({i, 1, 0.0});
            m.dirichlet.push_back({i, 2, 0.0});
        }
    }

    // Cosine radial bearing load (F_rad = 4500 N along +X)
    const double F_rad = 4500.0;
    const double r_brg = 0.026;
    const double w_brg = 0.012;
    const double pi = std::acos(-1.0);
    const double p0 = 4.0 * F_rad / (pi * r_brg * w_brg);
    auto bearing_p = [p0](const Node& pos, const std::array<double, 3>&) {
        double r = std::hypot(pos.x, pos.y);
        double cos_th = (r > 1e-12) ? (pos.x / r) : 0.0;
        return (cos_th > 0.0) ? (p0 * cos_th) : 0.0;
    };
    loads_3d::apply_surface_pressure(m, bearing_faces, bearing_p, true);

    // Peak reaction torque (T_peak = 120 N*m about +Z) on stator bore
    const double T_peak = 120.0;
    const double r_stator = 0.044;
    const double tau_theta = T_peak / (r_stator * std::max(1e-9, A_stator));
    {
        double gu[6], gv[6], gw[6];
        loads_3d::TriGauss6::points(gu, gv, gw);
        std::vector<double> N;
        for (const auto& face : stator_faces) {
            const int nfn = static_cast<int>(face.size());
            std::vector<std::array<double, 3>> nodal_f(nfn, {0.0, 0.0, 0.0});
            for (int g = 0; g < loads_3d::TriGauss6::NGP; ++g) {
                Node pos;
                std::array<double, 3> n_hat;
                double j_area = 0.0;
                loads_3d::eval_face_geometry(m, face, gu[g], gv[g], N, pos, n_hat, j_area);
                double r = std::hypot(pos.x, pos.y);
                double tx = (r > 1e-12) ? (-tau_theta * pos.y / r) : 0.0;
                double ty = (r > 1e-12) ? ( tau_theta * pos.x / r) : 0.0;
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
    // Step 3: Robotics KPIs (Temp, FoS, Bearing-Bore Ovalization)
    // ------------------------------------------------------------------
    double T_min_k = 1e9, T_max_k = -1e9;
    for (double Tv : m.temperature) {
        T_min_k = std::min(T_min_k, Tv);
        T_max_k = std::max(T_max_k, Tv);
    }

    double max_vm = 0.0;
    for (const auto& st : sres.stresses) {
        max_vm = std::max(max_vm, st.von_mises);
    }
    double max_disp = 0.0;
    for (int i = 0; i < m.num_nodes(); ++i) {
        double ux = sres.displacement[m.dof_index(i, 0)];
        double uy = sres.displacement[m.dof_index(i, 1)];
        double uz = sres.displacement[m.dof_index(i, 2)];
        max_disp = std::max(max_disp, std::sqrt(ux * ux + uy * uy + uz * uz));
    }

    double ur_min = 1e9, ur_max = -1e9;
    for (int i = 0; i < m.num_nodes(); ++i) {
        double r = std::hypot(m.nodes[i].x, m.nodes[i].y);
        if (std::abs(r - r_brg) < 5e-4 && m.nodes[i].z < 0.0122) {
            double ux = sres.displacement[m.dof_index(i, 0)];
            double uy = sres.displacement[m.dof_index(i, 1)];
            double ur = (ux * m.nodes[i].x + uy * m.nodes[i].y) / r;
            ur_min = std::min(ur_min, ur);
            ur_max = std::max(ur_max, ur);
        }
    }
    double ovalization_um = 2.0 * (ur_max - ur_min) * 1e6;
    double fos = sigma_yield / std::max(1.0, max_vm);

    std::cout << "\n--- Actuator Housing Summary ---" << std::endl;
    std::cout << "Temperature: " << (T_min_k - 273.15) << " C to " << (T_max_k - 273.15) << " C" << std::endl;
    std::cout << "Peak Von Mises: " << max_vm / 1e6 << " MPa (FoS=" << fos << ")" << std::endl;
    std::cout << "Max displacement: " << max_disp * 1e3 << " mm" << std::endl;
    std::cout << "Bearing-bore diametral ovalization: " << ovalization_um << " um" << std::endl;

    std::string outdir = "output/actuator_housing/simulations";
    std::filesystem::create_directories(outdir);
    vtk_export::write_vtu(outdir + "/result.vtu", m, sres.displacement, sres.stresses, m.temperature);

    {
        std::ofstream f(outdir + "/meta.json");
        f << std::setprecision(6)
          << "{\n"
          << "  \"case\": \"actuator_housing\",\n"
          << "  \"nodes\": " << m.num_nodes() << ",\n"
          << "  \"elements\": " << m.num_tet10s() << ",\n"
          << "  \"dof\": " << m.num_dofs() << ",\n"
          << "  \"T_min_c\": " << (T_min_k - 273.15) << ",\n"
          << "  \"T_max_c\": " << (T_max_k - 273.15) << ",\n"
          << "  \"stator_heat_w\": " << Q_stator_w << ",\n"
          << "  \"radial_load_n\": " << F_rad << ",\n"
          << "  \"torque_nm\": " << T_peak << ",\n"
          << "  \"max_von_mises_mpa\": " << max_vm / 1e6 << ",\n"
          << "  \"fos\": " << fos << ",\n"
          << "  \"max_disp_mm\": " << max_disp * 1e3 << ",\n"
          << "  \"bearing_ovalization_um\": " << ovalization_um << ",\n"
          << "  \"solve_time_ms\": " << sres.solve_time_ms << "\n"
          << "}\n";
    }

    return 0;
}
