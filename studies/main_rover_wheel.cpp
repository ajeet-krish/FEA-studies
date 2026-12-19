#include "fea.hpp"
#include "dynamics.hpp"
#include "gmsh_io.hpp"
#include "loads_3d.hpp"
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
// 3D MARS ROVER COMPLIANT TITANIUM FLEX-SPOKE WHEEL (Ti-6Al-4V, T10)
// Geometry: Grousered outer rim + 6 C-spring titanium spokes + central hub
// Static: 2.5 kN vertical rock-climb impact + 600 N lateral side-slope load
// Modal: First 4 natural vibration modes & frequencies (Hz)
// ==========================================================================

int main(int argc, char* argv[]) {
    std::string msh_path = (argc > 1) ? argv[1] : "cad/rover_wheel.msh";
    std::cout << "=== CrucibleFEA: Mars Rover Compliant Titanium Wheel (T10) ===" << std::endl;

    Mesh m_base = gmsh_io::load_msh(msh_path);
    // Ti-6Al-4V Grade 5
    m_base.mat = { 113.8e9, 0.342, 4430.0, 0.01, 8.6e-6, 6.7, 526.0 };
    const double sigma_yield = 880.0e6;

    std::cout << "Loaded Gmsh T10 mesh: " << m_base.num_nodes() << " nodes, "
              << m_base.num_tet10s() << " T10 elements, " << m_base.num_dofs() << " DOFs" << std::endl;

    std::vector<int> hub_bore_nodes;
    for (int i = 0; i < m_base.num_nodes(); ++i) {
        if (std::hypot(m_base.nodes[i].x, m_base.nodes[i].y) < 0.0225) {
            hub_bore_nodes.push_back(i);
        }
    }

    // Extract exterior T6 faces and select bottom rock-impact contact patch
    std::map<std::array<int, 3>, int> face_tet_count;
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
        }
    }

    std::vector<std::vector<int>> rock_patch_faces;
    for (const auto& face : m_base.surface_sets.at("boundary_faces")) {
        if (face.size() < 6) continue;
        std::array<int, 3> key = { face[0], face[1], face[2] };
        std::sort(key.begin(), key.end());
        if (face_tet_count[key] != 1) continue;

        Node pos;
        std::array<double, 3> n_hat;
        double j_area = 0.0;
        std::vector<double> N;
        loads_3d::eval_face_geometry(m_base, face, 1.0 / 3.0, 1.0 / 3.0, N, pos, n_hat, j_area);
        if (pos.y < -0.154 && std::abs(pos.x) < 0.045) {
            rock_patch_faces.push_back(face);
        }
    }

    double A_patch = 0.0;
    {
        double gu[6], gv[6], gw[6];
        loads_3d::TriGauss6::points(gu, gv, gw);
        std::vector<double> N;
        for (const auto& face : rock_patch_faces) {
            for (int g = 0; g < loads_3d::TriGauss6::NGP; ++g) {
                Node pos;
                std::array<double, 3> n_hat;
                double j_area = 0.0;
                loads_3d::eval_face_geometry(m_base, face, gu[g], gv[g], N, pos, n_hat, j_area);
                A_patch += j_area * gw[g];
            }
        }
    }
    std::cout << "Hub bore nodes: " << hub_bore_nodes.size()
              << ", Rock patch faces: " << rock_patch_faces.size()
              << " (A=" << A_patch * 1e4 << " cm^2)" << std::endl;

    // ------------------------------------------------------------------
    // Step 1: Rock-Climb Impact Static Solve
    // ------------------------------------------------------------------
    Mesh m_static = m_base;
    for (int nid : hub_bore_nodes) {
        m_static.dirichlet.push_back({nid, 0, 0.0});
        m_static.dirichlet.push_back({nid, 1, 0.0});
        m_static.dirichlet.push_back({nid, 2, 0.0});
    }
    const double F_rad = 2500.0;
    const double F_lat = 600.0;
    loads_3d::apply_surface_traction(m_static, rock_patch_faces, {
        0.0, F_rad / std::max(1e-9, A_patch), F_lat / std::max(1e-9, A_patch)
    });

    fea::SolverConfig cfg;
    cfg.solver = has_eigen_backend() ? LinearSolverType::EIGEN_LDLT : LinearSolverType::CG;
    cfg.bc_mode = BCEnforcement::ELIMINATION;
    cfg.verbose = true;
    auto sres = fea::solve(m_static, cfg);

    // ------------------------------------------------------------------
    // Step 2: 3D Modal Analysis
    // ------------------------------------------------------------------
    Mesh m_modal = m_base;
    for (int nid : hub_bore_nodes) {
        m_modal.dirichlet.push_back({nid, 0, 0.0});
        m_modal.dirichlet.push_back({nid, 1, 0.0});
        m_modal.dirichlet.push_back({nid, 2, 0.0});
    }
    auto K_modal = fea::assemble(m_modal, IntegrationType::FULL).to_csr();
    auto modal_res = dynamics::modal_analysis(m_modal, K_modal, 4, 60, 1e-6);

    // ------------------------------------------------------------------
    // Step 3: KPIs & Export
    // ------------------------------------------------------------------
    double uy_sum = 0.0;
    int uy_cnt = 0;
    for (int i = 0; i < m_static.num_nodes(); ++i) {
        if (m_static.nodes[i].y < -0.154 && std::abs(m_static.nodes[i].x) < 0.045) {
            uy_sum += sres.displacement[m_static.dof_index(i, 1)];
            ++uy_cnt;
        }
    }
    double radial_flex_mm = (uy_sum / std::max(1, uy_cnt)) * 1e3;
    double k_wheel_n_mm = F_rad / std::max(1e-6, radial_flex_mm);

    double max_vm = 0.0;
    for (const auto& st : sres.stresses) max_vm = std::max(max_vm, st.von_mises);
    double fos = sigma_yield / std::max(1.0, max_vm);

    std::cout << "\n--- Mars Rover Wheel Summary ---" << std::endl;
    std::cout << "Radial rim flex: " << radial_flex_mm << " mm (stiffness=" << k_wheel_n_mm << " N/mm)" << std::endl;
    std::cout << "Peak Von Mises: " << max_vm / 1e6 << " MPa (FoS=" << fos << ")" << std::endl;
    std::cout << "Modal f1=" << modal_res.frequencies_hz[0]
              << " Hz, f2=" << modal_res.frequencies_hz[1]
              << " Hz, f3=" << modal_res.frequencies_hz[2] << " Hz" << std::endl;

    std::string outdir = "output/rover_wheel/simulations";
    std::filesystem::create_directories(outdir);
    vtk_export::write_vtu(outdir + "/result.vtu", m_static, sres.displacement, sres.stresses);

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
          << "  \"case\": \"rover_wheel\",\n"
          << "  \"nodes\": " << m_base.num_nodes() << ",\n"
          << "  \"elements\": " << m_base.num_tet10s() << ",\n"
          << "  \"dof\": " << m_base.num_dofs() << ",\n"
          << "  \"radial_load_n\": " << F_rad << ",\n"
          << "  \"lateral_load_n\": " << F_lat << ",\n"
          << "  \"radial_flex_mm\": " << radial_flex_mm << ",\n"
          << "  \"wheel_stiffness_n_mm\": " << k_wheel_n_mm << ",\n"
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
