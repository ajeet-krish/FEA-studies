#include "fea.hpp"
#include "dynamics.hpp"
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
// 3D HYPERSONIC TITANIUM GRID FIN (Falcon 9 / Super Heavy Style, Ti-6Al-4V, T10)
// Thermal: Mach 4 reentry aero-heating on leading edges (1150 K, h=450)
//          + supersonic cell flow (750 K, h=120) + upper-atmosphere radiation
// Structural: Coupled aero-heating + 85 kPa leading pressure + 18 kPa cell shear
// Modal: First 4 natural vibration modes & frequencies (Hz)
// ==========================================================================

int main(int argc, char* argv[]) {
    std::string msh_path = (argc > 1) ? argv[1] : "cad/grid_fin.msh";
    std::cout << "=== CrucibleFEA: Hypersonic Titanium Grid Fin (Ti-6Al-4V, T10) ===" << std::endl;

    Mesh m_base = gmsh_io::load_msh(msh_path);
    // Ti-6Al-4V Grade 5
    m_base.mat = { 113.8e9, 0.342, 4430.0, 0.01, 8.6e-6, 6.7, 526.0 };
    m_base.T_ref = 293.15;
    const double sigma_yield = 880.0e6;

    std::cout << "Loaded Gmsh T10 mesh: " << m_base.num_nodes() << " nodes, "
              << m_base.num_tet10s() << " T10 elements, " << m_base.num_dofs() << " DOFs" << std::endl;

    std::vector<int> shaft_root_nodes;
    for (int i = 0; i < m_base.num_nodes(); ++i) {
        if (m_base.nodes[i].x < 0.002) shaft_root_nodes.push_back(i);
    }

    // Extract exterior T6 faces oriented outward from solid
    std::map<std::array<int, 3>, int> face_tet_count;
    std::map<std::array<int, 3>, int> face_owner_tet;
    const int tet_face_corners[4][3] = {
        {0, 2, 1}, {0, 1, 3}, {1, 2, 3}, {2, 0, 3}
    };
    for (int e = 0; e < m_base.num_tet10s(); ++e) {
        const auto& elem = m_base.tet10_elements[e];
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

    std::vector<std::vector<int>> leading_faces;
    std::vector<std::vector<int>> cell_faces;
    std::vector<std::vector<int>> ext_rad_faces;

    for (auto face : m_base.surface_sets.at("boundary_faces")) {
        if (face.size() < 6) continue;
        std::array<int, 3> key = { face[0], face[1], face[2] };
        std::sort(key.begin(), key.end());
        if (face_tet_count[key] != 1) continue;

        int owner = face_owner_tet[key];
        const auto& elem = m_base.tet10_elements[owner];
        Node tet_c{0.0, 0.0, 0.0};
        for (int k = 0; k < 4; ++k) {
            tet_c.x += 0.25 * m_base.nodes[elem[k]].x;
            tet_c.y += 0.25 * m_base.nodes[elem[k]].y;
            tet_c.z += 0.25 * m_base.nodes[elem[k]].z;
        }

        Node pos;
        std::array<double, 3> n_hat;
        double j_area = 0.0;
        std::vector<double> N;
        loads_3d::eval_face_geometry(m_base, face, 1.0 / 3.0, 1.0 / 3.0, N, pos, n_hat, j_area);
        double dot_out = n_hat[0] * (pos.x - tet_c.x) +
                         n_hat[1] * (pos.y - tet_c.y) +
                         n_hat[2] * (pos.z - tet_c.z);
        if (dot_out < 0.0) {
            std::swap(face[1], face[2]);
            std::swap(face[3], face[5]);
        }

        if (pos.z > 0.0245) {
            leading_faces.push_back(face);
            ext_rad_faces.push_back(face);
        } else if (pos.z > -0.0245 && pos.z < 0.0245 && pos.x > 0.042) {
            cell_faces.push_back(face);
            ext_rad_faces.push_back(face);
        }
    }

    std::cout << "Shaft root nodes: " << shaft_root_nodes.size()
              << ", Leading faces: " << leading_faces.size()
              << ", Cell faces: " << cell_faces.size() << std::endl;

    // ------------------------------------------------------------------
    // Step 1: Mach 4 Reentry Aero-Heating Thermal Solve
    // ------------------------------------------------------------------
    std::vector<thermal::ThermalDirichletBC> t_bcs;
    for (int nid : shaft_root_nodes) t_bcs.push_back({nid, 320.0});

    thermal_3d::Thermal3DConfig tcfg;
    tcfg.rad_initial_T = 600.0;
    tcfg.rad_tol = 1e-4;
    tcfg.rad_max_iter = 25;

    auto tres = thermal_3d::solve_thermal_3d(
        m_base,
        t_bcs,
        {},
        {
            { leading_faces, 450.0, 1150.0 },
            { cell_faces, 120.0, 750.0 }
        },
        0.0,
        tcfg,
        {{ ext_rad_faces, 0.65, 250.0 }});
    if (!tres.success) {
        std::cerr << "Thermal 3D solve failed\n";
        return 1;
    }

    // ------------------------------------------------------------------
    // Step 2: Coupled Aero-Structural Solve
    // ------------------------------------------------------------------
    Mesh m_struct = m_base;
    m_struct.temperature = tres.temperature;
    for (int nid : shaft_root_nodes) {
        m_struct.dirichlet.push_back({nid, 0, 0.0});
        m_struct.dirichlet.push_back({nid, 1, 0.0});
        m_struct.dirichlet.push_back({nid, 2, 0.0});
    }

    loads_3d::apply_surface_pressure(m_struct, leading_faces, 85.0e3, true);
    loads_3d::apply_surface_traction(m_struct, cell_faces, {0.0, 0.0, -18.0e3});

    fea::SolverConfig cfg;
    cfg.solver = has_eigen_backend() ? LinearSolverType::EIGEN_LDLT : LinearSolverType::CG;
    cfg.bc_mode = BCEnforcement::ELIMINATION;
    cfg.verbose = true;
    auto sres = fea::solve(m_struct, cfg);

    // ------------------------------------------------------------------
    // Step 3: 3D Modal Analysis
    // ------------------------------------------------------------------
    Mesh m_modal = m_base;
    for (int nid : shaft_root_nodes) {
        m_modal.dirichlet.push_back({nid, 0, 0.0});
        m_modal.dirichlet.push_back({nid, 1, 0.0});
        m_modal.dirichlet.push_back({nid, 2, 0.0});
    }
    auto K_modal = fea::assemble(m_modal, IntegrationType::FULL).to_csr();
    auto modal_res = dynamics::modal_analysis(m_modal, K_modal, 4, 60, 1e-6);

    // ------------------------------------------------------------------
    // Step 4: KPIs & Export
    // ------------------------------------------------------------------
    double T_min_k = 1e9, T_max_k = -1e9;
    for (double Tv : tres.temperature) {
        T_min_k = std::min(T_min_k, Tv);
        T_max_k = std::max(T_max_k, Tv);
    }
    double max_disp = 0.0, max_vm = 0.0;
    for (int i = 0; i < m_struct.num_nodes(); ++i) {
        double ux = sres.displacement[m_struct.dof_index(i, 0)];
        double uy = sres.displacement[m_struct.dof_index(i, 1)];
        double uz = sres.displacement[m_struct.dof_index(i, 2)];
        max_disp = std::max(max_disp, std::sqrt(ux * ux + uy * uy + uz * uz));
    }
    for (const auto& st : sres.stresses) {
        max_vm = std::max(max_vm, st.von_mises);
    }
    double fos = sigma_yield / std::max(1.0, max_vm);

    std::cout << "\n--- Hypersonic Grid Fin Summary ---" << std::endl;
    std::cout << "Temp range: " << T_min_k << " K to " << T_max_k << " K ("
              << tres.newton_iterations << " rad iters)" << std::endl;
    std::cout << "Max tip deflection: " << max_disp * 1e3 << " mm" << std::endl;
    std::cout << "Peak Von Mises: " << max_vm / 1e6 << " MPa (FoS=" << fos << ")" << std::endl;
    std::cout << "Modal f1=" << modal_res.frequencies_hz[0]
              << " Hz, f2=" << modal_res.frequencies_hz[1]
              << " Hz, f3=" << modal_res.frequencies_hz[2] << " Hz" << std::endl;

    std::string outdir = "output/grid_fin/simulations";
    std::filesystem::create_directories(outdir);
    vtk_export::write_vtu(outdir + "/result.vtu", m_struct, sres.displacement, sres.stresses, tres.temperature);

    {
        std::ofstream f(outdir + "/modes.json");
        f << std::setprecision(6) << "{\n  \"frequencies_hz\": [";
        for (int j = 0; j < modal_res.num_modes; ++j) {
            f << modal_res.frequencies_hz[j] << (j + 1 < modal_res.num_modes ? ", " : "");
        }
        f << "],\n  \"mode_shapes\": [\n";
        for (int j = 0; j < modal_res.num_modes; ++j) {
            f << "    [";
            for (size_t k = 0; k < modal_res.mode_shapes[j].size(); ++k) {
                f << modal_res.mode_shapes[j][k]
                  << (k + 1 < modal_res.mode_shapes[j].size() ? "," : "");
            }
            f << "]" << (j + 1 < modal_res.num_modes ? "," : "") << "\n";
        }
        f << "  ]\n}\n";
    }

    {
        std::ofstream f(outdir + "/meta.json");
        f << std::setprecision(6)
          << "{\n"
          << "  \"case\": \"grid_fin\",\n"
          << "  \"nodes\": " << m_base.num_nodes() << ",\n"
          << "  \"elements\": " << m_base.num_tet10s() << ",\n"
          << "  \"dof\": " << m_base.num_dofs() << ",\n"
          << "  \"T_min_k\": " << T_min_k << ",\n"
          << "  \"T_max_k\": " << T_max_k << ",\n"
          << "  \"max_disp_mm\": " << max_disp * 1e3 << ",\n"
          << "  \"max_von_mises_mpa\": " << max_vm / 1e6 << ",\n"
          << "  \"fos\": " << fos << ",\n"
          << "  \"frequencies_hz\": ["
          << modal_res.frequencies_hz[0] << ", "
          << modal_res.frequencies_hz[1] << ", "
          << modal_res.frequencies_hz[2] << ", "
          << modal_res.frequencies_hz[3] << "],\n"
          << "  \"solve_time_ms\": " << sres.solve_time_ms << "\n"
          << "}\n";
    }

    return 0;
}
