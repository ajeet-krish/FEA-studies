#include "fea.hpp"
#include "gmsh_io.hpp"
#include "vtk_export.hpp"
#include "qdd_fea_common.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

// QDD 2D plane-strain gear tooth sector submodel (4340 steel, face width 7 mm).
// Three teeth of the 18T planet gear; tooth 0 loaded near tip on the drive flank
// by the sun-planet tangential force Ft and radial component Ft*tan(20 deg).
// Usage: FEA_QDDGearSlice <mesh.msh> <outdir> <Ft_N> <tag>

int main(int argc, char* argv[]) {
    if (argc < 5) {
        std::cerr << "Usage: FEA_QDDGearSlice <mesh.msh> <outdir> <Ft_N> <tag>\n";
        return 1;
    }
    std::string msh = argv[1], outdir = argv[2];
    double Ft = std::atof(argv[3]);
    std::string tag = argv[4];
    std::filesystem::create_directories(outdir);
    set_dimension(2);
    g_dim = 2;

    Mesh m = gmsh_io::load_msh(msh);
    if (m.tri_elements.empty()) {
        std::cerr << "No 2D triangles loaded\n";
        return 1;
    }
    m.dim = 2;
    m.mat = {205.0e9, 0.29, 7850.0, 0.007, 12.0e-6, 44.5, 460.0};
    m.plane = PlaneType::STRAIN;
    std::cout << "QDD gear slice " << tag << ": nodes=" << m.num_nodes()
              << " tris=" << m.num_tris() << " Ft=" << Ft << " N\n";

    // Fix inner hub arc (r <= 8.05 mm)
    int fixed = 0;
    for (int i = 0; i < m.num_nodes(); ++i) {
        const Node& n = m.nodes[i];
        double r = std::hypot(n.x, n.y);
        if (r <= 0.00805) {
            m.dirichlet.push_back({i, 0, 0.0});
            m.dirichlet.push_back({i, 1, 0.0});
            ++fixed;
        }
    }

    // Tooth profile geometry
    double module = 0.00125, zteeth = 18.0;
    double rp = module * zteeth / 2.0; // 11.25 mm
    double ra = rp + module;
    double rb = rp * std::cos(20.0 * std::acos(-1.0) / 180.0);
    double phi = 20.0 * std::acos(-1.0) / 180.0;
    double invp = std::tan(phi) - phi;
    double s = std::acos(-1.0) * module / 2.0 - 0.075e-3;
    double hp = s / (2.0 * rp);
    double thb = hp + invp;
    auto half_angle = [&](double r) {
        if (r <= rb + 1e-12) return thb;
        double ar = std::acos(std::max(-1.0, std::min(1.0, rb / r)));
        return hp + invp - (std::tan(ar) - ar);
    };
    // Contact point near tip on positive-angle flank of tooth centered at 0 rad
    double r_contact = 0.01195;
    double a_contact = half_angle(r_contact);
    double cx = r_contact * std::cos(a_contact);
    double cy = r_contact * std::sin(a_contact);
    double radius_patch = 0.00075;
    std::vector<int> load_nodes;
    for (int i = 0; i < m.num_nodes(); ++i) {
        double d = std::hypot(m.nodes[i].x - cx, m.nodes[i].y - cy);
        if (d <= radius_patch) load_nodes.push_back(i);
    }
    if (load_nodes.empty()) {
        // fall back: nearest node
        double best = 1e9; int bn = 0;
        for (int i = 0; i < m.num_nodes(); ++i) {
            double d = std::hypot(m.nodes[i].x - cx, m.nodes[i].y - cy);
            if (d < best) { best = d; bn = i; }
        }
        load_nodes.push_back(bn);
    }
    // Tangential and radial unit vectors at contact
    double tx = -std::sin(a_contact), ty = std::cos(a_contact);
    double rx = std::cos(a_contact), ry = std::sin(a_contact);
    double Fr = Ft * std::tan(phi);
    // Apply on positive-angle flank: normal force has tangential and inward radial components
    double fx = -Ft * tx - Fr * rx; // direction sign chosen to bend tooth; magnitude preserved
    double fy = -Ft * ty - Fr * ry;
    // Normalize to requested total force components? Keep Ft tangential and Fr radial
    double per = 1.0 / load_nodes.size();
    for (int nid : load_nodes) {
        m.neumann.push_back({nid, 0, fx * per});
        m.neumann.push_back({nid, 1, fy * per});
    }
    std::cout << "Fixed=" << fixed << " load_nodes=" << load_nodes.size()
              << " contact=(" << cx*1e3 << "," << cy*1e3 << ") mm\n";

    fea::SolverConfig cfg;
    cfg.solver = LinearSolverType::CG;
    cfg.prec = preconditioners::PreconditionerType::BLOCK_JACOBI;
    cfg.cg_max_iter = 20000;
    cfg.cg_tol = 1e-10;
    cfg.bc_mode = BCEnforcement::ELIMINATION;
    cfg.verbose = true;
    auto res = fea::solve(m, cfg);
    auto eq = qdd::check_equilibrium(m, res.displacement);
    std::cout << "Equilibrium force residual=" << eq.force_residual
              << " moment residual=" << eq.moment_residual << "\n";

    double max_vm = 0.0, root_vm = 0.0;
    Node worst{0,0,0};
    for (int e = 0; e < m.num_tris(); ++e) {
        const auto& el = m.tri_elements[e];
        Node c{0,0,0};
        for (int k = 0; k < 3; ++k) {
            c.x += m.nodes[el[k]].x / 3.0;
            c.y += m.nodes[el[k]].y / 3.0;
            c.z += m.nodes[el[k]].z / 3.0;
        }
        double r = std::hypot(c.x, c.y);
        double ang = std::atan2(c.y, c.x);
        double vm = res.stresses[e].von_mises;
        if (vm > max_vm) { max_vm = vm; worst = c; }
        // root fillet region of loaded tooth: r 9.4-10.6 mm, |angle| < 15 deg
        if (r > 0.0093 && r < 0.0107 && std::abs(ang) < 15.0 * std::acos(-1.0) / 180.0) {
            root_vm = std::max(root_vm, vm);
        }
    }
    double fos = 850.0e6 / std::max(max_vm, 1.0);
    double max_disp = 0.0;
    for (int i = 0; i < m.num_nodes(); ++i) {
        double ux = res.displacement[m.dof_index(i, 0)];
        double uy = res.displacement[m.dof_index(i, 1)];
        max_disp = std::max(max_disp, std::sqrt(ux*ux + uy*uy));
    }

    std::ofstream js(outdir + "/gear_" + tag + ".json");
    js << std::setprecision(8)
       << "{\n"
       << "  \"case\": \"gear_" << tag << "\",\n"
       << "  \"ft_n\": " << Ft << ",\n"
       << "  \"fr_n\": " << Fr << ",\n"
       << "  \"face_width_mm\": 7.0,\n"
       << "  \"nodes\": " << m.num_nodes() << ",\n"
       << "  \"tris\": " << m.num_tris() << ",\n"
       << "  \"max_von_mises_mpa\": " << max_vm / 1e6 << ",\n"
       << "  \"root_von_mises_mpa\": " << root_vm / 1e6 << ",\n"
       << "  \"worst_x_mm\": " << worst.x * 1e3 << ",\n"
       << "  \"worst_y_mm\": " << worst.y * 1e3 << ",\n"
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
    vtk_export::write_vtu(outdir + "/gear_" + tag + ".vtu", m, res.displacement, res.stresses);
    std::cout << "Gear " << tag << ": max VM " << max_vm / 1e6 << " MPa, root " << root_vm / 1e6
              << " MPa, FoS " << fos << "\n";
    return 0;
}
