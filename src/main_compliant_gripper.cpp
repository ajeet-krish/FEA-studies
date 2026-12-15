#include "fea.hpp"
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
// 3D MONOLITHIC COMPLIANT ROBOTIC GRIPPER (Ti-6Al-4V Living-Hinge Flexure, T10)
// BCs: Fixed rear base (x = 0), 120 N actuator pull (-X) on central pull-pin bore
// KPIs: Actuator input stroke, jaw pinch closure, amplification ratio, fatigue FoS
// ==========================================================================

int main(int argc, char* argv[]) {
    std::string msh_path = (argc > 1) ? argv[1] : "cad/compliant_gripper.msh";
    std::cout << "=== CrucibleFEA: Monolithic Compliant Robotic Gripper (Ti-6Al-4V, T10) ===" << std::endl;

    Mesh m = gmsh_io::load_msh(msh_path);
    // Ti-6Al-4V Grade 5
    m.mat = { 113.8e9, 0.342, 4430.0, 0.01, 8.6e-6, 6.7, 526.0 };
    const double sigma_yield = 880.0e6;
    const double sigma_fatigue = 450.0e6;

    std::cout << "Loaded Gmsh T10 mesh: " << m.num_nodes() << " nodes, "
              << m.num_tet10s() << " T10 elements, " << m.num_dofs() << " DOFs" << std::endl;

    // Fix rear mounting face (x == 0)
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (m.nodes[i].x < 5e-4) {
            m.dirichlet.push_back({i, 0, 0.0});
            m.dirichlet.push_back({i, 1, 0.0});
            m.dirichlet.push_back({i, 2, 0.0});
        }
    }

    // Extract exterior T6 faces and find central pull-pin hole (center (0.041, 0), r = 0.005)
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

    std::vector<std::vector<int>> pull_hole_faces;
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
        double r_pin = std::hypot(pos.x - 0.041, pos.y);
        if (std::abs(r_pin - 0.005) < 5e-4) {
            pull_hole_faces.push_back(face);
        }
    }

    double A_pull = 0.0;
    {
        double gu[6], gv[6], gw[6];
        loads_3d::TriGauss6::points(gu, gv, gw);
        std::vector<double> N;
        for (const auto& face : pull_hole_faces) {
            for (int g = 0; g < loads_3d::TriGauss6::NGP; ++g) {
                Node pos;
                std::array<double, 3> n_hat;
                double j_area = 0.0;
                loads_3d::eval_face_geometry(m, face, gu[g], gv[g], N, pos, n_hat, j_area);
                A_pull += j_area * gw[g];
            }
        }
    }

    const double F_pull = 1200.0;
    loads_3d::apply_surface_traction(m, pull_hole_faces, { -F_pull / std::max(1e-9, A_pull), 0.0, 0.0 });
    std::cout << "Pull-pin faces: " << pull_hole_faces.size() << " (A=" << A_pull * 1e4 << " cm^2)" << std::endl;

    fea::SolverConfig cfg;
    cfg.solver = has_eigen_backend() ? LinearSolverType::EIGEN_LDLT : LinearSolverType::CG;
    cfg.bc_mode = BCEnforcement::ELIMINATION;
    cfg.verbose = true;
    auto res = fea::solve(m, cfg);

    // Measure input stroke, jaw pinch closure, and peak stress
    double pull_ux_sum = 0.0;
    int pull_cnt = 0;
    double top_uy_sum = 0.0, bot_uy_sum = 0.0;
    int top_cnt = 0, bot_cnt = 0;

    for (int i = 0; i < m.num_nodes(); ++i) {
        const auto& p = m.nodes[i];
        double ux = res.displacement[m.dof_index(i, 0)];
        double uy = res.displacement[m.dof_index(i, 1)];
        if (p.x >= 0.028 && p.x <= 0.054 && std::abs(p.y) < 0.012) {
            pull_ux_sum += ux;
            ++pull_cnt;
        }
        if (p.x > 0.140 && p.y > 0.008) {
            top_uy_sum += uy;
            ++top_cnt;
        }
        if (p.x > 0.140 && p.y < -0.008) {
            bot_uy_sum += uy;
            ++bot_cnt;
        }
    }

    double input_stroke_mm = std::abs(pull_ux_sum / std::max(1, pull_cnt)) * 1e3;
    double top_uy_mm = (top_uy_sum / std::max(1, top_cnt)) * 1e3;
    double bot_uy_mm = (bot_uy_sum / std::max(1, bot_cnt)) * 1e3;
    double jaw_closure_mm = bot_uy_mm - top_uy_mm;
    double amp_ratio = jaw_closure_mm / std::max(1e-6, input_stroke_mm);

    double max_vm = 0.0;
    for (const auto& st : res.stresses) max_vm = std::max(max_vm, st.von_mises);
    double fos_yield = sigma_yield / std::max(1.0, max_vm);
    double fos_fatigue = sigma_fatigue / std::max(1.0, max_vm);

    std::cout << "\n--- Compliant Gripper Summary ---" << std::endl;
    std::cout << "Actuator input stroke (-X): " << input_stroke_mm << " mm" << std::endl;
    std::cout << "Jaw pinch closure: " << jaw_closure_mm << " mm (amplification=" << amp_ratio << "x)" << std::endl;
    std::cout << "Peak Von Mises: " << max_vm / 1e6 << " MPa (Yield FoS=" << fos_yield
              << ", Fatigue FoS=" << fos_fatigue << ")" << std::endl;

    std::string outdir = "output/compliant_gripper/simulations";
    std::filesystem::create_directories(outdir);
    vtk_export::write_vtu(outdir + "/result.vtu", m, res.displacement, res.stresses);

    {
        std::ofstream f(outdir + "/meta.json");
        f << std::setprecision(6)
          << "{\n"
          << "  \"case\": \"compliant_gripper\",\n"
          << "  \"nodes\": " << m.num_nodes() << ",\n"
          << "  \"elements\": " << m.num_tet10s() << ",\n"
          << "  \"dof\": " << m.num_dofs() << ",\n"
          << "  \"pull_force_n\": " << F_pull << ",\n"
          << "  \"input_stroke_mm\": " << input_stroke_mm << ",\n"
          << "  \"jaw_closure_mm\": " << jaw_closure_mm << ",\n"
          << "  \"amplification_ratio\": " << amp_ratio << ",\n"
          << "  \"max_von_mises_mpa\": " << max_vm / 1e6 << ",\n"
          << "  \"fos_yield\": " << fos_yield << ",\n"
          << "  \"fos_fatigue\": " << fos_fatigue << ",\n"
          << "  \"solve_time_ms\": " << res.solve_time_ms << "\n"
          << "}\n";
    }

    return 0;
}
