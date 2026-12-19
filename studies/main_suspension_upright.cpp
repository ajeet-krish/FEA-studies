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
// 3D MOTORSPORT SUSPENSION UPRIGHT / WHEEL HUB KNUCKLE (7075-T6, T10)
// BCs: Fixed upper/lower wishbone ball-joint bores + steering tie-rod bore
// Loads: Combined 3g bump (8.5 kN) + 1.5g cornering (4.2 kN) + 1.5g braking
//        (4.2 kN at hub + 3.6 kN caliper ear tangential reaction)
// ==========================================================================

int main(int argc, char* argv[]) {
    std::string msh_path = (argc > 1) ? argv[1] : "cad/suspension_upright.msh";
    std::cout << "=== CrucibleFEA: Motorsport Suspension Upright (7075-T6, T10) ===" << std::endl;

    Mesh m = gmsh_io::load_msh(msh_path);
    // 7075-T6 Aluminum
    m.mat = { 71.7e9, 0.33, 2810.0, 0.01, 23.6e-6, 130.0, 960.0 };
    const double sigma_yield = 503.0e6;

    std::cout << "Loaded Gmsh T10 mesh: " << m.num_nodes() << " nodes, "
              << m.num_tet10s() << " T10 elements, " << m.num_dofs() << " DOFs" << std::endl;

    // Fix upper/lower ball-joint bores and steering tie-rod bore
    int fixed_nodes = 0;
    for (int i = 0; i < m.num_nodes(); ++i) {
        const auto& p = m.nodes[i];
        bool is_upper = std::hypot(p.x, p.y - 0.105) < 0.0066;
        bool is_lower = std::hypot(p.x, p.y + 0.095) < 0.0076;
        bool is_steer = std::hypot(p.x - 0.095, p.y + 0.025) < 0.0056;
        if (is_upper || is_lower || is_steer) {
            m.dirichlet.push_back({i, 0, 0.0});
            m.dirichlet.push_back({i, 1, 0.0});
            m.dirichlet.push_back({i, 2, 0.0});
            ++fixed_nodes;
        }
    }

    // Extract exterior T6 faces for wheel bearing bore & twin brake caliper bores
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

    std::vector<std::vector<int>> bearing_faces;
    std::vector<std::vector<int>> caliper_faces;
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

        if (std::abs(std::hypot(pos.x, pos.y) - 0.030) < 6e-4) {
            bearing_faces.push_back(face);
        } else if (std::hypot(pos.x + 0.082, pos.y - 0.052) < 0.0058 ||
                   std::hypot(pos.x + 0.082, pos.y + 0.052) < 0.0058) {
            caliper_faces.push_back(face);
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

    double A_brg = integrate_area(bearing_faces);
    double A_cal = integrate_area(caliper_faces);
    std::cout << "Fixed pickup nodes: " << fixed_nodes
              << ", Bearing faces: " << bearing_faces.size() << " (A=" << A_brg * 1e4 << " cm^2)"
              << ", Caliper faces: " << caliper_faces.size() << " (A=" << A_cal * 1e4 << " cm^2)" << std::endl;

    // Combined 3g bump + 1.5g cornering + 1.5g braking
    loads_3d::apply_surface_traction(m, bearing_faces, {
        -4200.0 / std::max(1e-9, A_brg),
         8500.0 / std::max(1e-9, A_brg),
         4200.0 / std::max(1e-9, A_brg)
    });
    loads_3d::apply_surface_traction(m, caliper_faces, {
        0.0,
        3600.0 / std::max(1e-9, A_cal),
        0.0
    });

    fea::SolverConfig cfg;
    cfg.solver = has_eigen_backend() ? LinearSolverType::EIGEN_LDLT : LinearSolverType::CG;
    cfg.bc_mode = BCEnforcement::ELIMINATION;
    cfg.verbose = true;
    auto res = fea::solve(m, cfg);

    // KPIs: peak Von Mises, FoS, max deflection, wheel-bearing bore ovalization
    double max_disp = 0.0, max_vm = 0.0;
    for (int i = 0; i < m.num_nodes(); ++i) {
        double ux = res.displacement[m.dof_index(i, 0)];
        double uy = res.displacement[m.dof_index(i, 1)];
        double uz = res.displacement[m.dof_index(i, 2)];
        max_disp = std::max(max_disp, std::sqrt(ux * ux + uy * uy + uz * uz));
    }
    for (const auto& st : res.stresses) max_vm = std::max(max_vm, st.von_mises);

    double ur_min = 1e9, ur_max = -1e9;
    for (int i = 0; i < m.num_nodes(); ++i) {
        double r = std::hypot(m.nodes[i].x, m.nodes[i].y);
        if (std::abs(r - 0.030) < 6e-4) {
            double ux = res.displacement[m.dof_index(i, 0)];
            double uy = res.displacement[m.dof_index(i, 1)];
            double ur = (ux * m.nodes[i].x + uy * m.nodes[i].y) / r;
            ur_min = std::min(ur_min, ur);
            ur_max = std::max(ur_max, ur);
        }
    }
    double ovalization_um = 2.0 * (ur_max - ur_min) * 1e6;
    double fos = sigma_yield / std::max(1.0, max_vm);

    std::cout << "\n--- Motorsport Suspension Upright Summary ---" << std::endl;
    std::cout << "Max deflection: " << max_disp * 1e3 << " mm" << std::endl;
    std::cout << "Peak Von Mises: " << max_vm / 1e6 << " MPa (FoS=" << fos << ")" << std::endl;
    std::cout << "Wheel-bearing bore ovalization: " << ovalization_um << " um" << std::endl;

    std::string outdir = "output/suspension_upright/simulations";
    std::filesystem::create_directories(outdir);
    vtk_export::write_vtu(outdir + "/result.vtu", m, res.displacement, res.stresses);

    {
        std::ofstream f(outdir + "/meta.json");
        f << std::setprecision(6)
          << "{\n"
          << "  \"case\": \"suspension_upright\",\n"
          << "  \"nodes\": " << m.num_nodes() << ",\n"
          << "  \"elements\": " << m.num_tet10s() << ",\n"
          << "  \"dof\": " << m.num_dofs() << ",\n"
          << "  \"bump_load_n\": 8500,\n"
          << "  \"corner_load_n\": 4200,\n"
          << "  \"brake_load_n\": 4200,\n"
          << "  \"max_disp_mm\": " << max_disp * 1e3 << ",\n"
          << "  \"max_von_mises_mpa\": " << max_vm / 1e6 << ",\n"
          << "  \"fos\": " << fos << ",\n"
          << "  \"bearing_ovalization_um\": " << ovalization_um << ",\n"
          << "  \"solve_time_ms\": " << res.solve_time_ms << "\n"
          << "}\n";
    }

    return 0;
}
