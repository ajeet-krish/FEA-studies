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

// QDD stator_housing static FEA.
// Fix six M4 lug holes (BCD 106), apply ring-gear reaction torque,
// radial 500 N + overturning 20 Nm at the 74 mm H7 bearing seat.
// Usage: FEA_QDDHousing <mesh.msh> <outdir> <torque_Nm> <radial_N> <moment_Nm> <tag>

int main(int argc, char* argv[]) {
    if (argc < 7) {
        std::cerr << "Usage: FEA_QDDHousing <mesh.msh> <outdir> <torque_Nm> <radial_N> <moment_Nm> <tag> [ring]\n";
        return 1;
    }
    std::string msh = argv[1], outdir = argv[2];
    double torque = std::atof(argv[3]);
    double radial = std::atof(argv[4]);
    double moment = std::atof(argv[5]);
    std::string tag = argv[6];
    bool ring_mode = (argc >= 8 && std::string(argv[7]) == "ring");
    std::filesystem::create_directories(outdir);

    Mesh m = gmsh_io::load_msh(msh);
    qdd::clean_degenerate_tet10(m);
    bool has_ring_volume = m.volume_sets.find("bearing_ring") != m.volume_sets.end() &&
                           m.volume_sets.find("housing") != m.volume_sets.end();
    if (has_ring_volume) ring_mode = true;
    Material al6061 = {69.0e9, 0.33, 2700.0, 0.01, 23.6e-6, 167.0, 897.0};
    Material steel4340 = {205.0e9, 0.29, 7850.0, 0.01, 12.0e-6, 44.5, 460.0};
    if (ring_mode && has_ring_volume) {
        m.assign_volume_material("housing", al6061);
        m.assign_volume_material("bearing_ring", steel4340);
    } else {
        m.mat = al6061;
        ring_mode = false;
    }
    m.plane = PlaneType::STRESS;
    std::cout << "QDD housing " << tag << ": nodes=" << m.num_nodes()
              << " tet10=" << m.num_tet10s() << " dof=" << m.num_dofs() << "\n";

    // Fix six M4 lug hole surfaces (dia 4.5 mm, BCD 106 mm, z 22-32 mm)
    const double pi = std::acos(-1.0);
    double r_bcd = 0.053;
    double r_hole = 0.00225;
    std::vector<int> lug_nodes;
    for (int i = 0; i < m.num_nodes(); ++i) {
        const Node& n = m.nodes[i];
        if (n.z < 0.0218 || n.z > 0.0322) continue;
        double r = std::hypot(n.x, n.y);
        if (r < r_bcd - 0.004 || r > r_bcd + 0.004) continue;
        for (int k = 0; k < 6; ++k) {
            double ang = (30.0 + 60.0 * k) * pi / 180.0;
            double cx = r_bcd * std::cos(ang), cy = r_bcd * std::sin(ang);
            double d = std::hypot(n.x - cx, n.y - cy);
            if (std::abs(d - r_hole) < 0.00035) {
                m.dirichlet.push_back({i, 0, 0.0});
                m.dirichlet.push_back({i, 1, 0.0});
                m.dirichlet.push_back({i, 2, 0.0});
                lug_nodes.push_back(i);
                break;
            }
        }
    }
    std::sort(lug_nodes.begin(), lug_nodes.end());
    lug_nodes.erase(std::unique(lug_nodes.begin(), lug_nodes.end()), lug_nodes.end());
    std::cout << "Fixed lug-hole nodes: " << lug_nodes.size() << "\n";

    auto faces = qdd::boundary_faces(m);
    std::vector<int> ring_faces, seat_faces;
    double r_ring_weighted = 0.0, area_ring = 0.0;
    double seat_r_sum = 0.0, seat_zc_sum = 0.0, area_seat = 0.0;
    for (int fi = 0; fi < static_cast<int>(faces.size()); ++fi) {
        const auto& f = faces[fi];
        double r = std::hypot(f.centroid.x, f.centroid.y);
        // internal 54T ring gear tooth zone z 21-29 mm, r 32-36 mm
        if (f.centroid.z > 0.0208 && f.centroid.z < 0.0294 && r > 0.0315 && r < 0.0366) {
            ring_faces.push_back(fi);
            r_ring_weighted += r * f.area;
            area_ring += f.area;
        }
        // Load surface: bare housing Ø74 H7 seat r=37 mm, or bonded ring inner bore Ø58 r=29 mm
        double r_load_target = ring_mode ? 0.029 : 0.037;
        if (std::abs(r - r_load_target) < 0.00040 && f.centroid.z >= 0.0299 && f.centroid.z <= 0.0371) {
            seat_faces.push_back(fi);
            seat_r_sum += r * f.area;
            seat_zc_sum += f.centroid.z * f.area;
            area_seat += f.area;
        }
    }
    double r_ring = area_ring > 0 ? r_ring_weighted / area_ring : 0.03375;
    double r_seat = area_seat > 0 ? seat_r_sum / area_seat : (ring_mode ? 0.029 : 0.037);
    double z_seat_c = area_seat > 0 ? seat_zc_sum / area_seat : 0.0335;
    std::cout << "Ring faces=" << ring_faces.size() << " area=" << area_ring * 1e4
              << " cm2 r_eff=" << r_ring * 1e3 << " mm\n";
    std::cout << "Seat faces=" << seat_faces.size() << " area=" << area_seat * 1e4
              << " cm2 r=" << r_seat * 1e3 << " mm zc=" << z_seat_c * 1e3 << " mm\n";

    // Ring gear reaction torque: tangential traction tau_theta = T / integral(r dA)
    double int_r = 0.0;
    for (int fi : ring_faces) int_r += std::hypot(faces[fi].centroid.x, faces[fi].centroid.y) * faces[fi].area;
    double tau_ring = torque / std::max(int_r, 1e-12);
    qdd::apply_traction(m, faces, ring_faces, [&](const Node& pos, const std::array<double, 3>&) {
        double r = std::hypot(pos.x, pos.y);
        std::array<double, 3> t = {0, 0, 0};
        if (r > 1e-9) {
            t[0] = -tau_ring * pos.y / r;
            t[1] = tau_ring * pos.x / r;
        }
        return t;
    });

    // Bearing seat radial + overturning moment traction.
    // Radial load along +X; overturning moment about Y.
    double seat_len = 0.007;
    double p_rad = radial > 0 ? 2.0 * radial / (pi * r_seat * seat_len) : 0.0;
    double p_mom = moment != 0 ? 12.0 * moment / (pi * r_seat * seat_len * seat_len) : 0.0;
    qdd::apply_traction(m, faces, seat_faces, [&](const Node& pos, const std::array<double, 3>&) {
        double r = std::hypot(pos.x, pos.y);
        if (r < 1e-9) return std::array<double, 3>{0, 0, 0};
        double cs = pos.x / r;
        double zrel = (pos.z - z_seat_c) / (0.5 * seat_len);
        double p = p_rad * cs + p_mom * zrel * cs;
        return std::array<double, 3>{p * pos.x / r, p * pos.y / r, 0.0};
    });

    fea::SolverConfig cfg;
    cfg.solver = LinearSolverType::CG;
    cfg.prec = preconditioners::PreconditionerType::JACOBI;
    cfg.cg_max_iter = 12000;
    cfg.cg_tol = 1e-5;
    cfg.bc_mode = BCEnforcement::ELIMINATION;
    cfg.verbose = true;
    auto res = fea::solve(m, cfg);
    auto eq = qdd::check_equilibrium(m, res.displacement);
    std::cout << "Equilibrium force residual=" << eq.force_residual
              << " moment residual=" << eq.moment_residual << "\n";

    double max_vm = 0.0, max_lug_vm = 0.0, max_web_vm = 0.0;
    double max_vm_housing = 0.0, max_vm_ring = 0.0;
    int worst_el = -1;
    int n_el = m.num_tet10s();
    int housing_mid = 0, ring_mid = -1;
    if (ring_mode && m.materials.size() >= 2) { housing_mid = 0; ring_mid = 1; }
    for (int e = 0; e < n_el; ++e) {
        const auto& el = m.tet10_elements[e];
        Node c{0,0,0};
        for (int k = 0; k < 4; ++k) {
            c.x += 0.25 * m.nodes[el[k]].x;
            c.y += 0.25 * m.nodes[el[k]].y;
            c.z += 0.25 * m.nodes[el[k]].z;
        }
        double vm = res.stresses[e].von_mises;
        if (vm > max_vm) { max_vm = vm; worst_el = e; }
        int mid = (e < static_cast<int>(m.element_material_ids.size())) ? m.element_material_ids[e] : 0;
        if (mid == ring_mid) max_vm_ring = std::max(max_vm_ring, vm);
        else max_vm_housing = std::max(max_vm_housing, vm);
        double r = std::hypot(c.x, c.y);
        if (mid != ring_mid && r > 0.041 && r < 0.050 && c.z > 0.021 && c.z < 0.033) {
            max_lug_vm = std::max(max_lug_vm, vm);
        }
    }
    (void)max_web_vm;

    // Bearing seat ovalization: radial displacements of seat-surface nodes.
    // In ring mode the seat is the bonded housing/ring interface at r = 37 mm.
    std::vector<char> on_seat(m.num_nodes(), 0);
    if (ring_mode) {
        for (int i = 0; i < m.num_nodes(); ++i) {
            const Node& n = m.nodes[i];
            double r = std::hypot(n.x, n.y);
            if (std::abs(r - 0.037) < 0.00045 && n.z >= 0.0299 && n.z <= 0.0371) on_seat[i] = 1;
        }
    } else {
        for (int fi : seat_faces) for (int nid : faces[fi].face) on_seat[nid] = 1;
    }
    double ur_max = -1e9, ur_min = 1e9;
    double c2 = 0.0, s2 = 0.0, a0 = 0.0;
    int nseat_nodes = 0;
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (!on_seat[i]) continue;
        const Node& n = m.nodes[i];
        double r = std::hypot(n.x, n.y);
        if (r < 1e-9) continue;
        double ux = res.displacement[m.dof_index(i, 0)];
        double uy = res.displacement[m.dof_index(i, 1)];
        double ur = (ux * n.x + uy * n.y) / r;
        ur_max = std::max(ur_max, ur);
        ur_min = std::min(ur_min, ur);
        double th = std::atan2(n.y, n.x);
        double w = 2.0 * th;
        a0 += ur; c2 += ur * std::cos(w); s2 += ur * std::sin(w);
        ++nseat_nodes;
    }
    if (nseat_nodes > 0) { a0 /= nseat_nodes; c2 *= 2.0 / nseat_nodes; s2 *= 2.0 / nseat_nodes; }
    double oval_um = (ur_max > ur_min) ? 2.0 * (ur_max - ur_min) * 1e6 : 0.0;
    double oval_fourier_um = 4.0 * std::hypot(c2, s2) * 1e6; // diametral 2-theta amplitude
    double max_disp = 0.0;
    for (int i = 0; i < m.num_nodes(); ++i) {
        double ux = res.displacement[m.dof_index(i, 0)];
        double uy = res.displacement[m.dof_index(i, 1)];
        double uz = res.displacement[m.dof_index(i, 2)];
        max_disp = std::max(max_disp, std::sqrt(ux*ux + uy*uy + uz*uz));
    }
    double housing_fos = 276.0e6 / std::max(ring_mode ? max_vm_housing : max_vm, 1.0);
    double ring_fos = (ring_mode && max_vm_ring > 0.0) ? 850.0e6 / max_vm_ring : 0.0;
    double fos = (ring_mode && ring_fos > 0.0) ? std::min(housing_fos, ring_fos) : housing_fos;
    double rate_limit = 3.6e6 / (pi / 180.0 * 1.0); // dummy
    (void)rate_limit;
    // Max twist of seat (for completeness)
    double max_ut = 0.0;
    for (int fi : seat_faces) {
        for (int nid : faces[fi].face) {
            const Node& n = m.nodes[nid];
            double r = std::hypot(n.x, n.y);
            if (r < 1e-9) continue;
            double ux = res.displacement[m.dof_index(nid, 0)];
            double uy = res.displacement[m.dof_index(nid, 1)];
            max_ut = std::max(max_ut, std::abs(-n.y * ux + n.x * uy) / r);
        }
    }

    std::ofstream js(outdir + "/housing_" + tag + ".json");
    js << std::setprecision(8)
       << "{\n"
       << "  \"case\": \"housing_" << tag << "\",\n"
       << "  \"torque_nm\": " << torque << ",\n"
       << "  \"radial_n\": " << radial << ",\n"
       << "  \"moment_nm\": " << moment << ",\n"
       << "  \"nodes\": " << m.num_nodes() << ",\n"
       << "  \"tet10\": " << n_el << ",\n"
       << "  \"max_von_mises_mpa\": " << max_vm / 1e6 << ",\n"
       << "  \"max_von_mises_housing_mpa\": " << max_vm_housing / 1e6 << ",\n"
       << "  \"max_von_mises_ring_mpa\": " << (ring_mode ? max_vm_ring / 1e6 : 0.0) << ",\n"
       << "  \"ring_mode\": " << (ring_mode ? "true" : "false") << ",\n"
       << "  \"lug_root_max_von_mises_mpa\": " << max_lug_vm / 1e6 << ",\n"
       << "  \"housing_fos\": " << housing_fos << ",\n"
       << "  \"ring_fos\": " << ring_fos << ",\n"
       << "  \"safety_factor_yield\": " << fos << ",\n"
       << "  \"max_displacement_mm\": " << max_disp * 1e3 << ",\n"
       << "  \"bearing_seat_ovalization_um\": " << oval_um << ",\n"
       << "  \"bearing_seat_ovalization_fourier_um\": " << oval_fourier_um << ",\n"
       << "  \"bearing_seat_max_tangential_disp_um\": " << max_ut * 1e6 << ",\n"
       << "  \"h7_tolerance_um\": 30.0,\n"
       << "  \"h7_pass\": " << (oval_um < 30.0 ? "true" : "false") << ",\n"
       << "  \"cg_iterations\": " << res.cg_iterations << ",\n"
       << "  \"solve_time_ms\": " << res.solve_time_ms << ",\n"
       << "  \"cg_converged\": " << (res.cg_converged ? "true" : "false") << ",\n"
       << "  \"equilibrium_force_residual\": " << eq.force_residual << ",\n"
       << "  \"equilibrium_moment_residual\": " << eq.moment_residual << ",\n"
       << "  \"applied_force_n\": " << eq.applied_force_n << ",\n"
       << "  \"applied_moment_nm\": " << eq.applied_moment_nm << "\n"
       << "}\n";
    vtk_export::write_vtu(outdir + "/housing_" + tag + ".vtu", m, res.displacement, res.stresses);
    std::cout << "Housing " << tag << ": max VM " << max_vm / 1e6 << " MPa, housing " << max_vm_housing/1e6 << " MPa, ring " << max_vm_ring/1e6 << " MPa, lug " << max_lug_vm / 1e6
              << " MPa, FoS " << fos << ", oval " << oval_um << " um\n";
    return 0;
}
