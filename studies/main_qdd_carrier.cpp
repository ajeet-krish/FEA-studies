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

// QDD carrier_output static FEA (7075-T6).
// Fix 3 planet pin bores (dia 8 mm, r 22.5 mm, 120 deg), torque at 6 M5 output holes
// (BCD 50 mm), radial 500 N + overturning 20 Nm at the 58 mm journal.
// Usage: FEA_QDDCarrier <mesh.msh> <outdir> <torque_Nm> <radial_N> <moment_Nm> <tag>

int main(int argc, char* argv[]) {
    if (argc < 7) {
        std::cerr << "Usage: FEA_QDDCarrier <mesh.msh> <outdir> <torque_Nm> <radial_N> <moment_Nm> <tag>\n";
        return 1;
    }
    std::string msh = argv[1], outdir = argv[2];
    double torque = std::atof(argv[3]);
    double radial = std::atof(argv[4]);
    double moment = std::atof(argv[5]);
    std::string tag = argv[6];
    std::filesystem::create_directories(outdir);

    Mesh m = gmsh_io::load_msh(msh);
    // 7075-T6
    m.mat = {71.7e9, 0.33, 2810.0, 0.01, 23.6e-6, 130.0, 960.0};
    qdd::clean_degenerate_tet10(m);
    std::cout << "QDD carrier " << tag << ": nodes=" << m.num_nodes()
              << " tet10=" << m.num_tet10s() << " dof=" << m.num_dofs() << "\n";

    const double pi = std::acos(-1.0);
    double pin_centers[3][2] = {
        {0.0225, 0.0},
        {-0.01125, 0.01948557158514987},
        {-0.01125, -0.01948557158514987}
    };
    int fixed_nodes = 0;
    for (int i = 0; i < m.num_nodes(); ++i) {
        const Node& n = m.nodes[i];
        if (n.z < 0.0294 || n.z > 0.0341) continue;
        bool fix = false;
        for (int k = 0; k < 3; ++k) {
            double d = std::hypot(n.x - pin_centers[k][0], n.y - pin_centers[k][1]);
            if (std::abs(d - 0.004) < 0.00035) { fix = true; break; }
        }
        if (fix) {
            m.dirichlet.push_back({i, 0, 0.0});
            m.dirichlet.push_back({i, 1, 0.0});
            m.dirichlet.push_back({i, 2, 0.0});
            ++fixed_nodes;
        }
    }
    std::cout << "Fixed pin-bore nodes: " << fixed_nodes << "\n";

    auto faces = qdd::boundary_faces(m);
    std::vector<int> hole_faces, journal_faces;
    double hole_r_area = 0.0;
    double jr_r_sum = 0.0, jr_z_sum = 0.0, jr_area = 0.0;
    for (int fi = 0; fi < static_cast<int>(faces.size()); ++fi) {
        const auto& f = faces[fi];
        double r = std::hypot(f.centroid.x, f.centroid.y);
        // output M5 holes: radius 2.1 mm at BCD 25 mm, z 35-42 mm
        if (f.centroid.z > 0.0348 && f.centroid.z < 0.0422) {
            for (int k = 0; k < 6; ++k) {
                double ang = (30.0 + 60.0 * k) * pi / 180.0;
                double cx = 0.025 * std::cos(ang), cy = 0.025 * std::sin(ang);
                double d = std::hypot(f.centroid.x - cx, f.centroid.y - cy);
                if (std::abs(d - 0.0021) < 0.00030) {
                    hole_faces.push_back(fi);
                    hole_r_area += r * f.area;
                    break;
                }
            }
        }
        // journal OD 58 mm (r=29 mm), z 30-37 mm
        if (std::abs(r - 0.029) < 0.00035 && f.centroid.z >= 0.0298 && f.centroid.z <= 0.0372) {
            journal_faces.push_back(fi);
            jr_r_sum += r * f.area;
            jr_z_sum += f.centroid.z * f.area;
            jr_area += f.area;
        }
    }
    double r_jr = jr_area > 0 ? jr_r_sum / jr_area : 0.029;
    double z_jr_c = jr_area > 0 ? jr_z_sum / jr_area : 0.0335;
    std::cout << "Output-hole faces=" << hole_faces.size() << " journal faces=" << journal_faces.size()
              << " area=" << jr_area * 1e4 << " cm2\n";

    // Torque at 6 output holes (tangent about Z)
    double tau_hole = torque / std::max(hole_r_area, 1e-12);
    qdd::apply_traction(m, faces, hole_faces, [&](const Node& pos, const std::array<double, 3>&) {
        double r = std::hypot(pos.x, pos.y);
        std::array<double, 3> t = {0,0,0};
        if (r > 1e-9) {
            t[0] = -tau_hole * pos.y / r;
            t[1] = tau_hole * pos.x / r;
        }
        return t;
    });

    if (radial != 0.0 || moment != 0.0) {
        double L = 0.007;
        double p_rad = radial != 0 ? 2.0 * radial / (pi * r_jr * L) : 0.0;
        double p_mom = moment != 0 ? 12.0 * moment / (pi * r_jr * L * L) : 0.0;
        qdd::apply_traction(m, faces, journal_faces, [&](const Node& pos, const std::array<double, 3>&) {
            double r = std::hypot(pos.x, pos.y);
            if (r < 1e-9) return std::array<double, 3>{0,0,0};
            double cs = pos.x / r;
            double zrel = (pos.z - z_jr_c) / (0.5 * L);
            double p = p_rad * cs + p_mom * zrel * cs;
            return std::array<double, 3>{p * pos.x / r, p * pos.y / r, 0.0};
        });
    }

    fea::SolverConfig cfg;
    cfg.solver = LinearSolverType::CG;
    cfg.prec = preconditioners::PreconditionerType::JACOBI;
    cfg.cg_max_iter = 20000;
    cfg.cg_tol = 1e-9;
    cfg.bc_mode = BCEnforcement::ELIMINATION;
    cfg.verbose = true;
    auto res = fea::solve(m, cfg);
    auto eq = qdd::check_equilibrium(m, res.displacement);
    std::cout << "Equilibrium force residual=" << eq.force_residual
              << " moment residual=" << eq.moment_residual << "\n";

    double max_vm = 0.0, max_pocket_vm = 0.0;
    int n_el = m.num_tet10s();
    Node worst_pocket{0,0,0};
    for (int e = 0; e < n_el; ++e) {
        const auto& el = m.tet10_elements[e];
        Node c{0,0,0};
        for (int k = 0; k < 4; ++k) {
            c.x += 0.25 * m.nodes[el[k]].x;
            c.y += 0.25 * m.nodes[el[k]].y;
            c.z += 0.25 * m.nodes[el[k]].z;
        }
        double vm = res.stresses[e].von_mises;
        max_vm = std::max(max_vm, vm);
        double r = std::hypot(c.x, c.y);
        if (c.z > 0.0340 && c.z < 0.0421 && r > 0.0105 && r < 0.0225) {
            if (vm > max_pocket_vm) { max_pocket_vm = vm; worst_pocket = c; }
        }
    }

    // Output flange twist: mean tangential displacement / r on z = 42 mm face nodes
    double theta_sum = 0.0;
    int n_flange = 0;
    for (int i = 0; i < m.num_nodes(); ++i) {
        const Node& n = m.nodes[i];
        if (n.z < 0.0417) continue;
        double r2 = n.x * n.x + n.y * n.y;
        if (r2 < 0.0065 * 0.0065) continue;
        // Only outer flange top face material (not pocket floors; z near 42 mm)
        double ux = res.displacement[m.dof_index(i, 0)];
        double uy = res.displacement[m.dof_index(i, 1)];
        double dtheta = (-n.y * ux + n.x * uy) / r2;
        theta_sum += dtheta;
        ++n_flange;
    }
    double theta_rad = n_flange > 0 ? std::abs(theta_sum / n_flange) : 0.0;
    double kt = torque != 0 && theta_rad > 1e-15 ? torque / theta_rad : 0.0;
    double windup_arcmin = theta_rad * 180.0 / pi * 60.0;
    double max_disp = 0.0;
    for (int i = 0; i < m.num_nodes(); ++i) {
        double ux = res.displacement[m.dof_index(i, 0)];
        double uy = res.displacement[m.dof_index(i, 1)];
        double uz = res.displacement[m.dof_index(i, 2)];
        max_disp = std::max(max_disp, std::sqrt(ux*ux + uy*uy + uz*uz));
    }
    double fos = 503.0e6 / std::max(max_vm, 1.0);

    std::ofstream js(outdir + "/carrier_" + tag + ".json");
    js << std::setprecision(8)
       << "{\n"
       << "  \"case\": \"carrier_" << tag << "\",\n"
       << "  \"torque_nm\": " << torque << ",\n"
       << "  \"radial_n\": " << radial << ",\n"
       << "  \"moment_nm\": " << moment << ",\n"
       << "  \"nodes\": " << m.num_nodes() << ",\n"
       << "  \"tet10\": " << n_el << ",\n"
       << "  \"max_von_mises_mpa\": " << max_vm / 1e6 << ",\n"
       << "  \"pocket_web_max_von_mises_mpa\": " << max_pocket_vm / 1e6 << ",\n"
       << "  \"pocket_web_worst_x_mm\": " << worst_pocket.x * 1e3 << ",\n"
       << "  \"pocket_web_worst_y_mm\": " << worst_pocket.y * 1e3 << ",\n"
       << "  \"pocket_web_worst_z_mm\": " << worst_pocket.z * 1e3 << ",\n"
       << "  \"safety_factor_yield\": " << fos << ",\n"
       << "  \"torsional_stiffness_nm_per_rad\": " << kt << ",\n"
       << "  \"flange_twist_rad\": " << theta_rad << ",\n"
       << "  \"flange_windup_arcmin\": " << windup_arcmin << ",\n"
       << "  \"flange_nodes_used\": " << n_flange << ",\n"
       << "  \"max_displacement_mm\": " << max_disp * 1e3 << ",\n"
       << "  \"cg_iterations\": " << res.cg_iterations << ",\n"
       << "  \"solve_time_ms\": " << res.solve_time_ms << ",\n"
       << "  \"cg_converged\": " << (res.cg_converged ? "true" : "false") << ",\n"
       << "  \"equilibrium_force_residual\": " << eq.force_residual << ",\n"
       << "  \"equilibrium_moment_residual\": " << eq.moment_residual << ",\n"
       << "  \"applied_force_n\": " << eq.applied_force_n << ",\n"
       << "  \"applied_moment_nm\": " << eq.applied_moment_nm << "\n"
       << "}\n";
    vtk_export::write_vtu(outdir + "/carrier_" + tag + ".vtu", m, res.displacement, res.stresses);
    std::cout << "Carrier " << tag << ": max VM " << max_vm / 1e6 << " MPa, pocket web "
              << max_pocket_vm / 1e6 << " MPa, FoS " << fos << ", kt " << kt
              << " Nm/rad, windup " << windup_arcmin << " arcmin\n";
    return 0;
}
