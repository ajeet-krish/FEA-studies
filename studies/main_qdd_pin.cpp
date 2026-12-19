#include "fea.hpp"
#include "gmsh_io.hpp"
#include "qdd_fea_common.hpp"
#include "vtk_export.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>
#include <chrono>

// QDD planet pin FEA (4340 steel, dia 8 x 12.5 mm, cantilevered in carrier).
// Usage: FEA_QDDPin <mesh.msh> <outdir> <pin_load_N> <tag>

int main(int argc, char* argv[]) {
    if (argc < 5) {
        std::cerr << "Usage: FEA_QDDPin <mesh.msh> <outdir> <pin_load_N> <tag>\n";
        return 1;
    }
    std::string msh = argv[1], outdir = argv[2];
    double load_n = std::atof(argv[3]);
    std::string tag = argv[4];
    std::filesystem::create_directories(outdir);

    Mesh m = gmsh_io::load_msh(msh);
    m.mat = {205.0e9, 0.29, 7850.0, 0.01, 12.0e-6, 44.5, 460.0};
    qdd::clean_degenerate_tet10(m);
    std::cout << "QDD pin " << tag << ": nodes=" << m.num_nodes()
              << " tet10=" << m.num_tet10s() << " load=" << load_n << " N\n";

    // Fix cylindrical + end section inside carrier bore (z >= 29.5 mm)
    int fixed_nodes = 0;
    for (int i = 0; i < m.num_nodes(); ++i) {
        const Node& n = m.nodes[i];
        if (n.z >= 0.02945) {
            m.dirichlet.push_back({i, 0, 0.0});
            m.dirichlet.push_back({i, 1, 0.0});
            m.dirichlet.push_back({i, 2, 0.0});
            ++fixed_nodes;
        }
    }

    // Pin axis location in assembly coordinates
    double cx_all = 0.0, cy_all = 0.0;
    for (const auto& n : m.nodes) { cx_all += n.x; cy_all += n.y; }
    cx_all /= std::max(1, m.num_nodes()); cy_all /= std::max(1, m.num_nodes());
    auto faces = qdd::boundary_faces(m);
    std::vector<int> loaded_faces;
    for (int fi = 0; fi < static_cast<int>(faces.size()); ++fi) {
        const auto& f = faces[fi];
        if (f.centroid.z < 0.0214 || f.centroid.z > 0.0286) continue;
        double lx = f.centroid.x - cx_all, ly = f.centroid.y - cy_all;
        double r = std::hypot(lx, ly);
        if (std::abs(r - 0.004) < 0.0004 && lx / std::max(r, 1e-9) > 0.0) {
            loaded_faces.push_back(fi);
        }
    }
    double r_pin = 0.004, w_planet = 0.007;
    double p0 = 2.0 * load_n / (std::acos(-1.0) * r_pin * w_planet);
    qdd::apply_traction(m, faces, loaded_faces, [&](const Node& pos, const std::array<double, 3>&) {
        double lx = pos.x - cx_all, ly = pos.y - cy_all;
        double r = std::hypot(lx, ly);
        if (r < 1e-9) return std::array<double, 3>{0,0,0};
        double cs = lx / r;
        return std::array<double, 3>{-p0 * cs * lx / r, -p0 * cs * ly / r, 0.0};
    });

    fea::SolverConfig cfg;
    cfg.solver = LinearSolverType::CG;
    cfg.prec = preconditioners::PreconditionerType::JACOBI;
    cfg.cg_max_iter = 10000;
    cfg.cg_tol = 1e-9;
    cfg.bc_mode = BCEnforcement::ELIMINATION;
    cfg.verbose = false;
    auto res = fea::solve(m, cfg);
    auto eq = qdd::check_equilibrium(m, res.displacement);
    std::cout << "Equilibrium force residual=" << eq.force_residual
              << " moment residual=" << eq.moment_residual << "\n";

    double max_vm = 0.0;
    for (const auto& s : res.stresses) max_vm = std::max(max_vm, s.von_mises);
    double max_disp = 0.0;
    for (int i = 0; i < m.num_nodes(); ++i) {
        double ux = res.displacement[m.dof_index(i, 0)];
        double uy = res.displacement[m.dof_index(i, 1)];
        double uz = res.displacement[m.dof_index(i, 2)];
        max_disp = std::max(max_disp, std::sqrt(ux*ux + uy*uy + uz*uz));
    }
    double fos = 850.0e6 / std::max(max_vm, 1.0);

    std::ofstream js(outdir + "/pin_" + tag + ".json");
    js << std::setprecision(8)
       << "{\n"
       << "  \"case\": \"pin_" << tag << "\",\n"
       << "  \"load_n\": " << load_n << ",\n"
       << "  \"fixed_nodes\": " << fixed_nodes << ",\n"
       << "  \"loaded_faces\": " << loaded_faces.size() << ",\n"
       << "  \"max_von_mises_mpa\": " << max_vm / 1e6 << ",\n"
       << "  \"safety_factor_yield\": " << fos << ",\n"
       << "  \"max_displacement_um\": " << max_disp * 1e6 << ",\n"
       << "  \"cg_iterations\": " << res.cg_iterations << ",\n"
       << "  \"solve_time_ms\": " << res.solve_time_ms << ",\n"
       << "  \"cg_converged\": " << (res.cg_converged ? "true" : "false") << ",\n"
       << "  \"equilibrium_force_residual\": " << eq.force_residual << ",\n"
       << "  \"equilibrium_moment_residual\": " << eq.moment_residual << ",\n"
       << "  \"applied_force_n\": " << eq.applied_force_n << ",\n"
       << "  \"applied_moment_nm\": " << eq.applied_moment_nm << "\n"
       << "}\n";
    vtk_export::write_vtu(outdir + "/pin_" + tag + ".vtu", m, res.displacement, res.stresses);
    std::cout << "Pin " << tag << ": max VM " << max_vm / 1e6 << " MPa, FoS " << fos
              << ", max disp " << max_disp * 1e6 << " um\n";
    return 0;
}
