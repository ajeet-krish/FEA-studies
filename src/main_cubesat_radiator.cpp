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
// 3D BIMETALLIC CUBESAT / SMALLSAT COLD-PLATE & AVIONICS RADIATOR (T10)
// Materials: Al 6061-T6 radiator/chassis + C11000 Copper heat spreader
// Thermal: Discrete avionics heat pads (RF PA 10 W, OBC 5 W, RW 4 W)
//          + nonlinear deep-space vacuum radiation (eps = 0.88, T_space = 4 K)
// Structural: CTE-mismatch thermoelasticity constrained at 4 M4 mounts
// ==========================================================================

int main(int argc, char* argv[]) {
    std::string msh_path = (argc > 1) ? argv[1] : "cad/cubesat_radiator.msh";
    std::cout << "=== CrucibleFEA: Bimetallic CubeSat Avionics Radiator (T10) ===" << std::endl;

    Mesh m = gmsh_io::load_msh(msh_path);
    const Material mat_al6061{ 68.9e9, 0.33, 2700.0, 0.01, 23.6e-6, 167.0, 896.0 };
    const Material mat_copper{ 117.0e9, 0.34, 8940.0, 0.01, 16.5e-6, 398.0, 385.0 };
    m.mat = mat_al6061;
    m.T_ref = 293.15;
    m.assign_volume_material("al6061_radiator", mat_al6061);
    m.assign_volume_material("cu_spreader", mat_copper);

    std::cout << "Loaded Gmsh T10 mesh: " << m.num_nodes() << " nodes, "
              << m.num_tet10s() << " T10 elements, " << m.num_dofs() << " DOFs" << std::endl;

    // Extract exterior T6 faces
    std::map<std::array<int, 3>, int> face_tet_count;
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
        }
    }

    std::vector<std::vector<int>> rf_pad_faces;
    std::vector<std::vector<int>> obc_pad_faces;
    std::vector<std::vector<int>> rw_pad_faces;
    std::vector<std::vector<int>> radiator_faces;

    for (const auto& face : m.surface_sets.at("boundary_faces")) {
        if (face.size() < 6) continue;
        std::array<int, 3> key = { face[0], face[1], face[2] };
        std::sort(key.begin(), key.end());
        if (face_tet_count[key] != 1) continue;

        Node pos;
        std::array<double, 3> n_hat;
        double j_area = 0.0;
        std::vector<double> N;
        loads_3d::eval_face_geometry(m, face, 1.0 / 3.0, 1.0 / 3.0, N, pos, n_hat, j_area);

        if (std::abs(pos.z + 0.003) < 2e-4 && pos.y >= 0.030 && pos.y <= 0.090) {
            if (pos.x >= 0.030 && pos.x <= 0.070) rf_pad_faces.push_back(face);
            else if (pos.x >= 0.080 && pos.x <= 0.120) obc_pad_faces.push_back(face);
            else if (pos.x >= 0.130 && pos.x <= 0.170) rw_pad_faces.push_back(face);
        } else if (pos.z >= 0.0079) {
            radiator_faces.push_back(face);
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

    double A_rf = integrate_area(rf_pad_faces);
    double A_obc = integrate_area(obc_pad_faces);
    double A_rw = integrate_area(rw_pad_faces);
    double A_rad = integrate_area(radiator_faces);
    std::cout << "Faces: rf_pad=" << rf_pad_faces.size()
              << ", obc_pad=" << obc_pad_faces.size()
              << ", rw_pad=" << rw_pad_faces.size()
              << ", radiator=" << radiator_faces.size()
              << " (A_rad=" << A_rad * 1e4 << " cm^2)" << std::endl;

    // ------------------------------------------------------------------
    // Step 1: 3D Nonlinear Vacuum Radiation Thermal Solve
    // ------------------------------------------------------------------
    const double P_rf = 10.0, P_obc = 5.0, P_rw = 4.0;
    const double P_total = P_rf + P_obc + P_rw;
    const double eps_rad = 0.88;
    const double T_space = 4.0;

    thermal_3d::Thermal3DConfig cfg_t;
    cfg_t.rad_initial_T = 310.0;
    cfg_t.rad_tol = 1e-6;
    cfg_t.rad_max_iter = 30;

    auto tres = thermal_3d::solve_thermal_3d(
        m,
        {},
        {
            { rf_pad_faces, P_rf / std::max(1e-9, A_rf) },
            { obc_pad_faces, P_obc / std::max(1e-9, A_obc) },
            { rw_pad_faces, P_rw / std::max(1e-9, A_rw) }
        },
        {},
        0.0,
        cfg_t,
        {{ radiator_faces, eps_rad, T_space }});
    if (!tres.success) {
        std::cerr << "Nonlinear radiation thermal 3D solve failed\n";
        return 1;
    }
    m.temperature = tres.temperature;

    // Verify radiative heat balance
    double Q_rad = 0.0;
    {
        constexpr double SIGMA_SB = 5.670374419e-8;
        double gu[6], gv[6], gw[6];
        loads_3d::TriGauss6::points(gu, gv, gw);
        std::vector<double> N;
        double T_sp4 = std::pow(T_space, 4);
        for (const auto& face : radiator_faces) {
            for (int g = 0; g < loads_3d::TriGauss6::NGP; ++g) {
                Node pos;
                std::array<double, 3> n_hat;
                double j_area = 0.0;
                loads_3d::eval_face_geometry(m, face, gu[g], gv[g], N, pos, n_hat, j_area);
                double T_g = 0.0;
                for (size_t i = 0; i < face.size(); ++i) T_g += N[i] * m.temperature[face[i]];
                Q_rad += eps_rad * SIGMA_SB * (std::pow(T_g, 4) - T_sp4) * j_area * gw[g];
            }
        }
    }
    double rad_bal_err_pct = std::abs(P_total - Q_rad) / P_total * 100.0;

    // ------------------------------------------------------------------
    // Step 2: 3D Bimetallic CTE-Mismatch Thermoelastic Solve
    // ------------------------------------------------------------------
    const double hole_xy[4][2] = {
        {0.010, 0.010}, {0.190, 0.010}, {0.010, 0.110}, {0.190, 0.110}
    };
    for (int i = 0; i < m.num_nodes(); ++i) {
        for (int h = 0; h < 4; ++h) {
            double dr = std::hypot(m.nodes[i].x - hole_xy[h][0], m.nodes[i].y - hole_xy[h][1]);
            if (dr < 0.0032) {
                m.dirichlet.push_back({i, 0, 0.0});
                m.dirichlet.push_back({i, 1, 0.0});
                m.dirichlet.push_back({i, 2, 0.0});
                break;
            }
        }
    }

    fea::SolverConfig cfg;
    cfg.solver = has_eigen_backend() ? LinearSolverType::EIGEN_LDLT : LinearSolverType::CG;
    cfg.bc_mode = BCEnforcement::ELIMINATION;
    cfg.verbose = true;
    auto sres = fea::solve(m, cfg);

    // ------------------------------------------------------------------
    // Step 3: Spacecraft KPIs & Export
    // ------------------------------------------------------------------
    double T_min_k = 1e9, T_max_k = -1e9;
    for (double Tv : m.temperature) {
        T_min_k = std::min(T_min_k, Tv);
        T_max_k = std::max(T_max_k, Tv);
    }

    auto pad_max_c = [&](const std::vector<std::vector<int>>& faces) {
        double tmax = -1e9;
        for (const auto& f : faces) {
            for (int nid : f) tmax = std::max(tmax, m.temperature[nid]);
        }
        return tmax - 273.15;
    };
    double T_rf_c = pad_max_c(rf_pad_faces);
    double T_obc_c = pad_max_c(obc_pad_faces);
    double T_rw_c = pad_max_c(rw_pad_faces);

    double vm_al_max = 0.0, vm_cu_max = 0.0;
    for (int e = 0; e < m.num_tet10s(); ++e) {
        double vm = sres.stresses[e].von_mises;
        if (m.element_material_ids[e] == 0) vm_al_max = std::max(vm_al_max, vm);
        else vm_cu_max = std::max(vm_cu_max, vm);
    }
    double max_disp = 0.0;
    for (int i = 0; i < m.num_nodes(); ++i) {
        double ux = sres.displacement[m.dof_index(i, 0)];
        double uy = sres.displacement[m.dof_index(i, 1)];
        double uz = sres.displacement[m.dof_index(i, 2)];
        max_disp = std::max(max_disp, std::sqrt(ux * ux + uy * uy + uz * uz));
    }

    double fos_al = 276.0e6 / std::max(1.0, vm_al_max);
    double fos_cu = 220.0e6 / std::max(1.0, vm_cu_max);

    std::cout << "\n--- CubeSat Avionics Radiator Summary ---" << std::endl;
    std::cout << "Newton-Raphson radiation: " << tres.newton_iterations
              << " iters, Q_in=" << P_total << " W, Q_rad=" << Q_rad
              << " W (err=" << rad_bal_err_pct << "%)" << std::endl;
    std::cout << "Temp range: " << (T_min_k - 273.15) << " C to " << (T_max_k - 273.15)
              << " C (RF=" << T_rf_c << " C, OBC=" << T_obc_c << " C, RW=" << T_rw_c << " C)" << std::endl;
    std::cout << "Al 6061 peak VM: " << vm_al_max / 1e6 << " MPa (FoS=" << fos_al << ")" << std::endl;
    std::cout << "Cu spreader peak VM: " << vm_cu_max / 1e6 << " MPa (FoS=" << fos_cu << ")" << std::endl;
    std::cout << "Max displacement: " << max_disp * 1e3 << " mm" << std::endl;

    std::string outdir = "output/cubesat_radiator/simulations";
    std::filesystem::create_directories(outdir);
    vtk_export::write_vtu(outdir + "/result.vtu", m, sres.displacement, sres.stresses, m.temperature);

    {
        std::ofstream f(outdir + "/meta.json");
        f << std::setprecision(6)
          << "{\n"
          << "  \"case\": \"cubesat_radiator\",\n"
          << "  \"nodes\": " << m.num_nodes() << ",\n"
          << "  \"elements\": " << m.num_tet10s() << ",\n"
          << "  \"dof\": " << m.num_dofs() << ",\n"
          << "  \"newton_iterations\": " << tres.newton_iterations << ",\n"
          << "  \"heat_in_w\": " << P_total << ",\n"
          << "  \"heat_rad_w\": " << Q_rad << ",\n"
          << "  \"rad_balance_err_pct\": " << rad_bal_err_pct << ",\n"
          << "  \"T_min_c\": " << (T_min_k - 273.15) << ",\n"
          << "  \"T_max_c\": " << (T_max_k - 273.15) << ",\n"
          << "  \"T_rf_c\": " << T_rf_c << ",\n"
          << "  \"T_obc_c\": " << T_obc_c << ",\n"
          << "  \"T_rw_c\": " << T_rw_c << ",\n"
          << "  \"al_max_vm_mpa\": " << vm_al_max / 1e6 << ",\n"
          << "  \"cu_max_vm_mpa\": " << vm_cu_max / 1e6 << ",\n"
          << "  \"fos_al\": " << fos_al << ",\n"
          << "  \"fos_cu\": " << fos_cu << ",\n"
          << "  \"max_disp_mm\": " << max_disp * 1e3 << ",\n"
          << "  \"solve_time_ms\": " << sres.solve_time_ms << "\n"
          << "}\n";
    }

    // ------------------------------------------------------------------
    // Step 4: 90-Minute LEO Orbital Eclipse Transient (55 min Sunlit / 35 min Eclipse)
    // ------------------------------------------------------------------
    thermal_3d::TransientThermal3DConfig orb_cfg;
    orb_cfg.dt = 300.0;        // 5-minute steps
    orb_cfg.num_steps = 18;    // 90 minutes
    orb_cfg.theta = 1.0;       // Backward Euler
    orb_cfg.initial_T = T_min_k;

    std::vector<thermal_3d::Thermal3DSurfaceFlux> orb_fluxes = {
        { rf_pad_faces, P_rf / std::max(1e-9, A_rf) },
        { obc_pad_faces, P_obc / std::max(1e-9, A_obc) },
        { rw_pad_faces, P_rw / std::max(1e-9, A_rw) }
    };
    std::vector<thermal_3d::Thermal3DRadiation> orb_rads = {
        { radiator_faces, eps_rad, T_space }
    };

    auto orb_res = thermal_3d::solve_transient_thermal_3d(
        m, {}, orb_fluxes, {}, orb_rads, orb_cfg,
        [](double t_sec) {
            return (t_sec <= 55.0 * 60.0) ? 1.0 : (4.0 / 19.0);  // 19 W sunlit -> 4 W eclipse standby
        });

    auto node_set_max_c = [&](const std::vector<std::vector<int>>& faces, const std::vector<double>& T_vec) {
        double tmax = -1e9;
        for (const auto& fc : faces)
            for (int nid : fc) tmax = std::max(tmax, T_vec[nid]);
        return tmax - 273.15;
    };

    {
        std::ofstream tf(outdir + "/transient_orbit.json");
        tf << std::setprecision(6) << "{\n  \"time_min\": [";
        for (size_t i = 0; i < orb_res.times.size(); ++i) {
            tf << (orb_res.times[i] / 60.0) << (i + 1 < orb_res.times.size() ? "," : "");
        }
        tf << "],\n  \"rf_c\": [";
        for (size_t i = 0; i < orb_res.history.size(); ++i) {
            tf << node_set_max_c(rf_pad_faces, orb_res.history[i]) << (i + 1 < orb_res.history.size() ? "," : "");
        }
        tf << "],\n  \"obc_c\": [";
        for (size_t i = 0; i < orb_res.history.size(); ++i) {
            tf << node_set_max_c(obc_pad_faces, orb_res.history[i]) << (i + 1 < orb_res.history.size() ? "," : "");
        }
        tf << "],\n  \"rw_c\": [";
        for (size_t i = 0; i < orb_res.history.size(); ++i) {
            tf << node_set_max_c(rw_pad_faces, orb_res.history[i]) << (i + 1 < orb_res.history.size() ? "," : "");
        }
        tf << "]\n}\n";
    }

    return 0;
}
