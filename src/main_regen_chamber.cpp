#include "fea.hpp"
#include "gmsh_io.hpp"
#include "loads_3d.hpp"
#include "thermal_3d.hpp"
#include "plasticity.hpp"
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
// 3D BIMETALLIC REGEN-COOLED ROCKET CHAMBER SECTOR (T10 Coupled Thermoelastic)
// Inner liner: CuCrZr (E = 128 GPa, nu = 0.34, alpha = 17e-6 /K, k = 320 W/mK)
// Closeout jacket: Inconel 718 (E = 205 GPa, nu = 0.29, alpha = 13e-6 /K, k = 11.4 W/mK)
// Loads: Hot-gas Robin BC (3200 K, 25 kW/m^2K), Cryo coolant Robin BC (120 K, 65 kW/m^2K),
//        Chamber pressure 15 MPa, Coolant pressure 22 MPa, Quarter-symmetry BCs.
// ==========================================================================

int main(int argc, char* argv[]) {
    std::string msh_path = (argc > 1) ? argv[1] : "cad/regen_chamber_sector.msh";
    std::cout << "=== CrucibleFEA: 3D Regen-Cooled Rocket Chamber Sector (T10) ===" << std::endl;

    Mesh m = gmsh_io::load_msh(msh_path);
    const Material mat_cucrzr{ 128.0e9, 0.34, 8900.0, 0.01, 17.0e-6, 320.0, 385.0 };
    const Material mat_inconel{ 205.0e9, 0.29, 8190.0, 0.01, 13.0e-6, 11.4, 435.0 };
    m.mat = mat_inconel;
    m.T_ref = 293.0;
    m.assign_volume_material("liner_cucrzr", mat_cucrzr);
    m.assign_volume_material("jacket_inconel", mat_inconel);

    const double L = 0.020;
    const double r_i = 0.050;
    const double r_o = 0.062;
    const double h_gas = 12000.0, T_gas = 2600.0;
    const double h_cool = 65000.0, T_cool = 120.0;
    const double h_out = 25.0, T_out = 300.0;
    const double p_chamber = 10.0e6;
    const double p_coolant = 15.0e6;

    std::cout << "Loaded Gmsh T10 mesh: " << m.num_nodes() << " nodes, "
              << m.num_tet10s() << " T10 elements, " << m.num_dofs() << " DOFs" << std::endl;

    // Build face-to-tet map to filter out internal bimetallic bond faces
    // and ensure every exterior boundary T6 face normal points outward from solid.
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

    std::vector<std::vector<int>> hot_gas_faces;
    std::vector<std::vector<int>> coolant_faces;
    std::vector<std::vector<int>> outer_faces;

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
        if (std::abs(r - r_i) < 4e-4) {
            hot_gas_faces.push_back(face);
        } else if (std::abs(r - r_o) < 4e-4) {
            outer_faces.push_back(face);
        } else if (pos.z > 2e-4 && pos.z < L - 2e-4 &&
                   pos.x > 2e-4 && pos.y > 2e-4 &&
                   r > r_i + 4e-4 && r < r_o - 4e-4) {
            coolant_faces.push_back(face);
        }
    }

    std::cout << "Classified exterior faces: hot_gas=" << hot_gas_faces.size()
              << ", coolant=" << coolant_faces.size()
              << ", outer=" << outer_faces.size() << std::endl;

    // ------------------------------------------------------------------
    // Step 1: 3D T10 Steady-State Thermal Solve
    // ------------------------------------------------------------------
    std::vector<thermal_3d::Thermal3DConvection> conv_bcs = {
        { hot_gas_faces, h_gas, T_gas },
        { coolant_faces, h_cool, T_cool },
        { outer_faces, h_out, T_out }
    };
    auto tres = thermal_3d::solve_thermal_3d(m, {}, {}, conv_bcs);
    if (!tres.success) {
        std::cerr << "Thermal 3D solve failed\n";
        return 1;
    }
    m.temperature = tres.temperature;

    auto integrate_conv_heat = [&](const std::vector<std::vector<int>>& faces, double h, double T_inf) {
        double gu[6], gv[6], gw[6];
        loads_3d::TriGauss6::points(gu, gv, gw);
        std::vector<double> N;
        double Q = 0.0;
        for (const auto& face : faces) {
            for (int g = 0; g < loads_3d::TriGauss6::NGP; ++g) {
                Node pos;
                std::array<double, 3> n_hat;
                double j_area = 0.0;
                loads_3d::eval_face_geometry(m, face, gu[g], gv[g], N, pos, n_hat, j_area);
                double T_g = 0.0;
                for (size_t i = 0; i < face.size(); ++i) T_g += N[i] * m.temperature[face[i]];
                Q += h * (T_inf - T_g) * j_area * gw[g];
            }
        }
        return Q;
    };

    double Q_in = integrate_conv_heat(hot_gas_faces, h_gas, T_gas);
    double Q_cool = -integrate_conv_heat(coolant_faces, h_cool, T_cool);
    double Q_out = -integrate_conv_heat(outer_faces, h_out, T_out);
    double q_bal_err_pct = std::abs(Q_in - (Q_cool + Q_out)) / std::max(1e-9, std::abs(Q_in)) * 100.0;

    // ------------------------------------------------------------------
    // Step 2: 3D T10 Coupled Thermoelastic Structural Solve
    // ------------------------------------------------------------------
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x) < 1e-5) m.dirichlet.push_back({i, 0, 0.0});
        if (std::abs(m.nodes[i].y) < 1e-5) m.dirichlet.push_back({i, 1, 0.0});
        if (std::abs(m.nodes[i].z) < 1e-5) m.dirichlet.push_back({i, 2, 0.0});
    }

    loads_3d::apply_surface_pressure(m, hot_gas_faces, p_chamber, true);
    loads_3d::apply_surface_pressure(m, coolant_faces, p_coolant, true);

    fea::SolverConfig cfg;
    cfg.solver = has_eigen_backend() ? LinearSolverType::EIGEN_LDLT : LinearSolverType::CG;
    cfg.bc_mode = BCEnforcement::ELIMINATION;
    cfg.verbose = true;
    auto sres = fea::solve(m, cfg);

    // ------------------------------------------------------------------
    // Step 3: Per-Material KPIs & Export
    // ------------------------------------------------------------------
    double T_min = 1e9, T_max = -1e9;
    double T_liner_max = -1e9, T_jacket_max = -1e9;
    for (int e = 0; e < m.num_tet10s(); ++e) {
        int mid = m.element_material_ids[e];
        for (int k = 0; k < 10; ++k) {
            double Tv = m.temperature[m.tet10_elements[e][k]];
            T_min = std::min(T_min, Tv);
            T_max = std::max(T_max, Tv);
            if (mid == 0) T_liner_max = std::max(T_liner_max, Tv);
            else T_jacket_max = std::max(T_jacket_max, Tv);
        }
    }

    double vm_liner_max = 0.0, vm_jacket_max = 0.0;
    for (int e = 0; e < m.num_tet10s(); ++e) {
        double vm = sres.stresses[e].von_mises;
        if (m.element_material_ids[e] == 0) vm_liner_max = std::max(vm_liner_max, vm);
        else vm_jacket_max = std::max(vm_jacket_max, vm);
    }

    double max_disp = 0.0;
    for (int i = 0; i < m.num_nodes(); ++i) {
        double ux = sres.displacement[m.dof_index(i, 0)];
        double uy = sres.displacement[m.dof_index(i, 1)];
        double uz = sres.displacement[m.dof_index(i, 2)];
        max_disp = std::max(max_disp, std::sqrt(ux * ux + uy * uy + uz * uz));
    }

    double fos_liner = 310.0e6 / std::max(1.0, vm_liner_max);
    double fos_jacket = 1035.0e6 / std::max(1.0, vm_jacket_max);

    // J2 Elasto-Plastic Thermal-Stress Pass (CuCrZr Sy=310 MPa, Inconel Sy=1035 MPa)
    plasticity::PlasticityConfig pcfg;
    pcfg.load_steps = 2;
    pcfg.max_nr_iter = 10;
    pcfg.tol = 5e-4;
    pcfg.modified_nr = true;
    pcfg.elem_sigma_y0.resize(m.num_tet10s());
    pcfg.elem_hardening_H.resize(m.num_tet10s());
    for (int e = 0; e < m.num_tet10s(); ++e) {
        if (m.element_material_ids[e] == 0) {
            pcfg.elem_sigma_y0[e] = 310.0e6;
            pcfg.elem_hardening_H[e] = 2.0e9;
        } else {
            pcfg.elem_sigma_y0[e] = 1035.0e6;
            pcfg.elem_hardening_H[e] = 4.0e9;
        }
    }
    auto f_mech = fea::build_rhs(m);
    auto pres = plasticity::solve_elastoplastic_t10(m, f_mech, pcfg);
    double ep_liner_max = 0.0, ep_vm_liner_max = 0.0;
    for (int e = 0; e < m.num_tet10s(); ++e) {
        if (m.element_material_ids[e] == 0) {
            ep_liner_max = std::max(ep_liner_max, pres.elem_eq_plastic_strain[e]);
            ep_vm_liner_max = std::max(ep_vm_liner_max, pres.elem_von_mises[e]);
        }
    }
    // Coffin-Manson CuCrZr LCF estimate: N_f = 0.5 * (eps_f' / (d_eps_p / 2))^(1/c), eps_f'=0.35, c=0.55
    double half_dp = std::max(0.5 * ep_liner_max, 1e-5);
    double lcf_cycles = 0.5 * std::pow(0.35 / half_dp, 1.0 / 0.55);

    std::cout << "\n--- Regen Chamber Sector Summary ---" << std::endl;
    std::cout << "Thermal solve: " << tres.solve_time_ms << " ms, Q_in=" << Q_in
              << " W, Q_cool=" << Q_cool << " W, balance_err=" << q_bal_err_pct << "%" << std::endl;
    std::cout << "T_min=" << T_min << " K, T_liner_max=" << T_liner_max
              << " K, T_jacket_max=" << T_jacket_max << " K" << std::endl;
    std::cout << "CuCrZr liner peak VM: " << vm_liner_max / 1e6 << " MPa (FoS=" << fos_liner << ")" << std::endl;
    std::cout << "Inconel jacket peak VM: " << vm_jacket_max / 1e6 << " MPa (FoS=" << fos_jacket << ")" << std::endl;
    std::cout << "Max displacement: " << max_disp * 1e3 << " mm" << std::endl;

    std::string outdir = "output/regen_chamber/simulations";
    std::filesystem::create_directories(outdir);
    vtk_export::write_vtu(outdir + "/result.vtu", m, sres.displacement, sres.stresses, m.temperature);

    {
        std::ofstream f(outdir + "/meta.json");
        f << std::setprecision(6)
          << "{\n"
          << "  \"case\": \"regen_chamber\",\n"
          << "  \"nodes\": " << m.num_nodes() << ",\n"
          << "  \"elements\": " << m.num_tet10s() << ",\n"
          << "  \"dof\": " << m.num_dofs() << ",\n"
          << "  \"T_min_k\": " << T_min << ",\n"
          << "  \"T_max_k\": " << T_max << ",\n"
          << "  \"T_liner_max_k\": " << T_liner_max << ",\n"
          << "  \"T_jacket_max_k\": " << T_jacket_max << ",\n"
          << "  \"heat_in_w\": " << Q_in << ",\n"
          << "  \"heat_coolant_w\": " << Q_cool << ",\n"
          << "  \"heat_balance_err_pct\": " << q_bal_err_pct << ",\n"
          << "  \"liner_max_vm_mpa\": " << vm_liner_max / 1e6 << ",\n"
          << "  \"jacket_max_vm_mpa\": " << vm_jacket_max / 1e6 << ",\n"
          << "  \"fos_liner\": " << fos_liner << ",\n"
          << "  \"fos_jacket\": " << fos_jacket << ",\n"
          << "  \"liner_ep_max_pct\": " << (ep_liner_max * 100.0) << ",\n"
          << "  \"liner_ep_vm_mpa\": " << (ep_vm_liner_max / 1e6) << ",\n"
          << "  \"liner_lcf_cycles\": " << lcf_cycles << ",\n"
          << "  \"max_disp_mm\": " << max_disp * 1e3 << ",\n"
          << "  \"thermal_time_ms\": " << tres.solve_time_ms << ",\n"
          << "  \"struct_time_ms\": " << sres.solve_time_ms << "\n"
          << "}\n";
    }

    return 0;
}
