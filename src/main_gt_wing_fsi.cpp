#include "fea.hpp"
#include "elements_3d.hpp"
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
#include <sstream>
#include <string>
#include <vector>

struct MappedFaceLoad {
    double cx, cy, cz, p_pa;
};

static std::vector<MappedFaceLoad> load_fsi_csv(const std::string& path, double load_factor) {
    std::vector<MappedFaceLoad> out;
    std::ifstream in(path);
    if (!in) {
        throw std::runtime_error("Failed to open FSI loads CSV: " + path);
    }
    std::string line;
    std::getline(in, line); // skip header
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        std::stringstream ss(line);
        std::string tok;
        std::vector<double> vals;
        while (std::getline(ss, tok, ',')) {
            vals.push_back(std::stod(tok));
        }
        if (vals.size() >= 10) {
            out.push_back({vals[7], vals[8], vals[9], vals[6] * load_factor});
        }
    }
    return out;
}

struct BondlineStats {
    int faces = 0;
    double area_m2 = 0.0;
    double mean_peel_mpa = 0.0;
    double peak_tensile_peel_mpa = 0.0;
    double peak_compressive_peel_mpa = 0.0;
    double mean_shear_mpa = 0.0;
    double peak_shear_mpa = 0.0;
};

int main(int argc, char* argv[]) {
    if (argc < 4) {
        std::cerr << "Usage: FEA_GtWingFSI <msh_path> <fsi_loads_csv> <out_prefix> [pylon_y_m] [load_factor]\n";
        return 1;
    }
    std::string msh_path = argv[1];
    std::string csv_path = argv[2];
    std::string out_prefix = argv[3];
    double pylon_y = (argc >= 5) ? std::stod(argv[4]) : 0.340;
    double load_factor = (argc >= 6) ? std::stod(argv[5]) : 1.0;

    std::cout << "=== CrucibleFEA: GT Swan-Neck Rear Wing One-Way FSI ===" << std::endl;
    std::cout << "Load factor: " << load_factor << " (gravity remains 1g)" << std::endl;
    Mesh m_base = gmsh_io::load_msh(msh_path);

    // Rev B materials: quasi-isotropic solid CFRP and 7075-T6 aluminum
    const Material mat_cfrp{70.0e9, 0.30, 1550.0, 0.01, 0.0, 0.0, 0.0};
    const Material mat_al{71.7e9, 0.33, 2810.0, 0.01, 0.0, 0.0, 0.0};
    const double sigma_yield_al_pa = 503.0e6;
    m_base.mat = mat_cfrp;
    m_base.materials = {mat_cfrp, mat_al};
    m_base.element_material_ids.assign(m_base.num_tet10s(), 0);

    std::cout << "Loaded Gmsh T10 mesh: " << m_base.num_nodes() << " nodes, "
              << m_base.num_tet10s() << " T10 elements, " << m_base.num_dofs() << " DOFs\n";

    // Compute exact half-span and full-wing mass from Tet10 volumes
    double half_mass_cfrp = 0.0;
    double half_mass_al = 0.0;
    std::vector<Node> elem_centroids(m_base.num_tet10s());
    std::vector<bool> elem_is_al(m_base.num_tet10s(), false);

    for (int e = 0; e < m_base.num_tet10s(); ++e) {
        const auto& elem = m_base.tet10_elements[e];
        Node c{0.0, 0.0, 0.0};
        for (int k = 0; k < 4; ++k) {
            c.x += 0.25 * m_base.nodes[elem[k]].x;
            c.y += 0.25 * m_base.nodes[elem[k]].y;
            c.z += 0.25 * m_base.nodes[elem[k]].z;
        }
        elem_centroids[e] = c;

        // Signed tet volume from 4 corner nodes
        const auto& p0 = m_base.nodes[elem[0]];
        const auto& p1 = m_base.nodes[elem[1]];
        const auto& p2 = m_base.nodes[elem[2]];
        const auto& p3 = m_base.nodes[elem[3]];
        double ax = p1.x - p0.x, ay = p1.y - p0.y, az = p1.z - p0.z;
        double bx = p2.x - p0.x, by = p2.y - p0.y, bz = p2.z - p0.z;
        double cx = p3.x - p0.x, cy = p3.y - p0.y, cz = p3.z - p0.z;
        double vol = std::abs(ax * (by * cz - bz * cy) - ay * (bx * cz - bz * cx) + az * (bx * cy - by * cx)) / 6.0;

        double y_rel = std::abs(std::abs(c.y) - pylon_y);
        bool is_al = (y_rel <= 0.030) &&
                     ((c.z < 0.218) || (c.x < 0.002) ||
                      (c.x >= 0.002 && c.x <= 0.160 && c.z > 0.258 && y_rel <= 0.018));
        if (is_al) {
            m_base.element_material_ids[e] = 1;
            half_mass_al += vol * mat_al.rho;
            elem_is_al[e] = true;
        } else {
            m_base.element_material_ids[e] = 0;
            half_mass_cfrp += vol * mat_cfrp.rho;
        }
    }
    double full_mass_kg = 2.0 * (half_mass_cfrp + half_mass_al);

    // Load mapped CFD pressures
    auto mapped_loads = load_fsi_csv(csv_path, load_factor);
    std::cout << "Loaded " << mapped_loads.size() << " mapped FSI face pressures\n";

    // Extract exterior T6 faces oriented outward
    std::map<std::array<int, 3>, int> face_tet_count;
    std::map<std::array<int, 3>, int> face_owner_tet;
    std::vector<std::array<int, 4>> face_adjacent_elems;
    std::map<std::array<int, 3>, std::array<int, 2>> face_elem_pair;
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
            int cnt = face_tet_count[key];
            if (cnt == 0) {
                face_owner_tet[key] = e;
                face_elem_pair[key] = {e, -1};
            } else if (cnt == 1) {
                face_elem_pair[key][1] = e;
            }
            face_tet_count[key] += 1;
        }
    }

    Mesh m_struct = m_base;
    int wetted_count = 0;
    double aero_fx_half = 0.0, aero_fy_half = 0.0, aero_fz_half = 0.0;
    double qgu[6], qgv[6], qgw[6];
    loads_3d::TriGauss6::points(qgu, qgv, qgw);
    for (auto face : m_base.surface_sets.at("boundary_faces")) {
        if (face.size() < 6) continue;
        std::array<int, 3> key = {face[0], face[1], face[2]};
        std::sort(key.begin(), key.end());
        if (face_tet_count[key] != 1) continue;

        int owner = face_owner_tet[key];
        const Node& tet_c = elem_centroids[owner];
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
            n_hat[0] = -n_hat[0];
            n_hat[1] = -n_hat[1];
            n_hat[2] = -n_hat[2];
        }

        // Skip Y=0 symmetry cut and Z=0 mounting foot bottom
        if (std::abs(pos.y) < 1e-4 && std::abs(n_hat[1]) > 0.9) continue;
        if (std::abs(pos.z) < 1e-4 && std::abs(n_hat[2]) > 0.9) continue;

        // Match nearest mapped load by centroid
        double best_d2 = 1e18;
        double p_pa = 0.0;
        for (const auto& ml : mapped_loads) {
            double dx = pos.x - ml.cx;
            double dy = pos.y - ml.cy;
            double dz = pos.z - ml.cz;
            double d2 = dx * dx + dy * dy + dz * dz;
            if (d2 < best_d2) {
                best_d2 = d2;
                p_pa = ml.p_pa;
            }
        }
        loads_3d::apply_surface_pressure(m_struct, {face}, p_pa, true);
        double face_area = 0.0;
        for (int g = 0; g < loads_3d::TriGauss6::NGP; ++g) {
            Node gpos;
            std::array<double, 3> gn;
            double gj = 0.0;
            std::vector<double> gN;
            loads_3d::eval_face_geometry(m_base, face, qgu[g], qgv[g], gN, gpos, gn, gj);
            face_area += gj * qgw[g];
        }
        aero_fx_half += -p_pa * n_hat[0] * face_area;
        aero_fy_half += -p_pa * n_hat[1] * face_area;
        aero_fz_half += -p_pa * n_hat[2] * face_area;
        wetted_count++;
    }
    std::cout << "Applied mapped CFD pressure to " << wetted_count << " wetted T6 faces\n";
    std::cout << "Mapped half-span aero force: Fx=" << aero_fx_half
              << " N, Fy=" << aero_fy_half << " N, Fz=" << aero_fz_half << " N\n";

    // Gravity (-9.81 m/s^2 in -Z), held at 1g for all load cases
    loads_3d::apply_body_force(m_struct, [](const Node&) -> std::array<double, 3> {
        return {0.0, 0.0, -9.81};
    });

    // Boundary conditions:
    // 1. Y = 0 symmetry (u_y = 0)
    // 2. Z = 0 foot bottom + foot flange bolt-hole region (u_x = u_y = u_z = 0)
    int sym_nodes = 0, fixed_nodes = 0;
    for (int i = 0; i < m_struct.num_nodes(); ++i) {
        const auto& nd = m_struct.nodes[i];
        if (std::abs(nd.y) < 1e-4) {
            m_struct.dirichlet.push_back({i, 1, 0.0});
            sym_nodes++;
        }
        if (nd.z < 1e-4) {
            m_struct.dirichlet.push_back({i, 0, 0.0});
            m_struct.dirichlet.push_back({i, 1, 0.0});
            m_struct.dirichlet.push_back({i, 2, 0.0});
            fixed_nodes++;
        }
    }
    std::cout << "BCs: " << sym_nodes << " symmetry nodes, " << fixed_nodes << " fixed base nodes\n";

    fea::SolverConfig cfg;
    cfg.solver = has_eigen_backend() ? LinearSolverType::EIGEN_LDLT : LinearSolverType::CG;
    cfg.bc_mode = BCEnforcement::ELIMINATION;
    cfg.verbose = true;
    auto sres = fea::solve(m_struct, cfg);

    // Global reaction equilibrium check: internal element forces minus applied RHS.
    auto f_ext = fea::build_rhs(m_struct);
    std::vector<double> internal(m_struct.num_dofs(), 0.0);
    for (int e = 0; e < m_struct.num_tet10s(); ++e) {
        const auto& elem = m_struct.tet10_elements[e];
        std::array<Node, 10> enodes;
        for (int k = 0; k < 10; ++k) enodes[k] = m_struct.nodes[elem[k]];
        auto Ke = elements::T10Element::stiffness(enodes, m_struct.material_for_element(e));
        auto dofs = elements::T10Element::dof_indices(elem);
        double ue[30];
        for (int i = 0; i < 30; ++i) ue[i] = sres.displacement[dofs[i]];
        for (int i = 0; i < 30; ++i) {
            double fi = 0.0;
            for (int j = 0; j < 30; ++j) fi += Ke[i][j] * ue[j];
            internal[dofs[i]] += fi;
        }
    }
    std::vector<bool> constrained(m_struct.num_dofs(), false);
    for (const auto& bc : m_struct.dirichlet) {
        int d = m_struct.dof_index(bc.node, bc.dof);
        if (d >= 0 && d < static_cast<int>(constrained.size())) constrained[d] = true;
    }
    auto sum_force_moment = [&](const std::vector<double>& vec, bool only_constrained,
                                double F[3], double M[3]) {
        F[0] = F[1] = F[2] = 0.0;
        M[0] = M[1] = M[2] = 0.0;
        for (int i = 0; i < m_struct.num_nodes(); ++i) {
            double fx = 0.0, fy = 0.0, fz = 0.0;
            for (int d = 0; d < 3; ++d) {
                int dof = m_struct.dof_index(i, d);
                if (only_constrained && !constrained[dof]) continue;
                double val = vec[dof];
                if (d == 0) fx = val;
                else if (d == 1) fy = val;
                else fz = val;
            }
            const auto& p = m_struct.nodes[i];
            F[0] += fx; F[1] += fy; F[2] += fz;
            M[0] += p.y * fz - p.z * fy;
            M[1] += p.z * fx - p.x * fz;
            M[2] += p.x * fy - p.y * fx;
        }
    };
    std::vector<double> residual(m_struct.num_dofs(), 0.0);
    for (int i = 0; i < m_struct.num_dofs(); ++i) residual[i] = internal[i] - f_ext[i];
    double F_app[3], M_app[3], F_react[3], M_react[3];
    sum_force_moment(f_ext, false, F_app, M_app);
    sum_force_moment(residual, true, F_react, M_react);
    double f_res[3] = {F_app[0] + F_react[0], F_app[1] + F_react[1], F_app[2] + F_react[2]};
    double m_res[3] = {M_app[0] + M_react[0], M_app[1] + M_react[1], M_app[2] + M_react[2]};
    double f_app_norm = std::sqrt(F_app[0]*F_app[0] + F_app[1]*F_app[1] + F_app[2]*F_app[2]);
    double f_res_norm = std::sqrt(f_res[0]*f_res[0] + f_res[1]*f_res[1] + f_res[2]*f_res[2]);
    double m_app_norm = std::sqrt(M_app[0]*M_app[0] + M_app[1]*M_app[1] + M_app[2]*M_app[2]);
    double m_res_norm = std::sqrt(m_res[0]*m_res[0] + m_res[1]*m_res[1] + m_res[2]*m_res[2]);
    double equiv_f_res = (f_app_norm > 1e-9) ? f_res_norm / f_app_norm : 0.0;
    double equiv_m_res = (m_app_norm > 1e-9) ? m_res_norm / m_app_norm : 0.0;
    std::cout << "Equilibrium: F_app=(" << F_app[0] << ", " << F_app[1] << ", " << F_app[2]
              << ") N, F_react=(" << F_react[0] << ", " << F_react[1] << ", " << F_react[2]
              << ") N, relative force residual=" << equiv_f_res
              << ", relative moment residual=" << equiv_m_res << std::endl;

    // Post-process deflections, twists, and material-separated stresses
    double tip_uz_min = 1e9, tip_uz_max = -1e9, tip_abs_uz = 0.0;
    double mid_abs_uz = 0.0, mid_uz_signed = 0.0;
    double tip_le_x = 1e9, tip_te_x = -1e9, tip_le_uz = 0.0, tip_te_uz = 0.0;
    double mid_le_x = 1e9, mid_te_x = -1e9, mid_le_uz = 0.0, mid_te_uz = 0.0;

    for (int i = 0; i < m_struct.num_nodes(); ++i) {
        const auto& nd = m_struct.nodes[i];
        double uz = sres.displacement[m_struct.dof_index(i, 2)];
        if (nd.y > 0.65) {
            if (std::abs(uz) > tip_abs_uz) {
                tip_abs_uz = std::abs(uz);
            }
            tip_uz_min = std::min(tip_uz_min, uz);
            tip_uz_max = std::max(tip_uz_max, uz);
        }
        if (nd.y > 0.685 && nd.z > 0.20 && nd.z < 0.32) {
            if (nd.x < tip_le_x) { tip_le_x = nd.x; tip_le_uz = uz; }
            if (nd.x > tip_te_x) { tip_te_x = nd.x; tip_te_uz = uz; }
        }
        if (nd.y < 0.02) {
            if (std::abs(uz) > mid_abs_uz) {
                mid_abs_uz = std::abs(uz);
                mid_uz_signed = uz;
            }
            if (nd.z > 0.20 && nd.z < 0.32) {
                if (nd.x < mid_le_x) { mid_le_x = nd.x; mid_le_uz = uz; }
                if (nd.x > mid_te_x) { mid_te_x = nd.x; mid_te_uz = uz; }
            }
        }
    }
    double tip_twist_deg = 0.0;
    if (tip_te_x - tip_le_x > 0.05) {
        tip_twist_deg = std::atan2(tip_te_uz - tip_le_uz, tip_te_x - tip_le_x) * 180.0 / M_PI;
    }
    double mid_twist_deg = 0.0;
    if (mid_te_x - mid_le_x > 0.05) {
        mid_twist_deg = std::atan2(mid_te_uz - mid_le_uz, mid_te_x - mid_le_x) * 180.0 / M_PI;
    }

    double al_max_vm = 0.0, al_nom_vm = 0.0;
    double cfrp_max_vm = 0.0, cfrp_nom_vm = 0.0;
    double root_fillet_max_vm = 0.0;
    double pocket_corner_max_vm = 0.0;
    Node root_fillet_peak_loc{0.0, 0.0, 0.0};
    Node pocket_corner_peak_loc{0.0, 0.0, 0.0};
    Node al_global_peak_loc{0.0, 0.0, 0.0};
    for (int e = 0; e < m_struct.num_tet10s(); ++e) {
        double vm = sres.stresses[e].von_mises;
        const Node& c = elem_centroids[e];
        if (elem_is_al[e]) {
            if (vm > al_max_vm) {
                al_max_vm = vm;
                al_global_peak_loc = c;
            }
            // Exclude 3 mm around Z=0 fixed base and Z=0.014 foot-pylon bonded seam
            if (c.z > 0.017 && c.z < 0.245) {
                al_nom_vm = std::max(al_nom_vm, vm);
            }
            // R2.0 root fillet blend just above footplate top at Z = 14 mm
            if (c.z >= 0.014 && c.z <= 0.018) {
                if (vm > root_fillet_max_vm) {
                    root_fillet_max_vm = vm;
                    root_fillet_peak_loc = c;
                }
            }
            // Pocket corner zones in upright blade (XZ pockets, blade near pylon centerplane)
            double y_rel = std::abs(std::abs(c.y) - pylon_y);
            bool in_pocket1 = (c.x >= -0.125 && c.x <= -0.025 && c.z >= 0.042 && c.z <= 0.130);
            bool in_pocket2 = (c.x >= -0.095 && c.x <= -0.025 && c.z >= 0.138 && c.z <= 0.198);
            if (y_rel <= 0.014 && (in_pocket1 || in_pocket2)) {
                if (vm > pocket_corner_max_vm) {
                    pocket_corner_max_vm = vm;
                    pocket_corner_peak_loc = c;
                }
            }
        } else {
            cfrp_max_vm = std::max(cfrp_max_vm, vm);
            if (c.y < 0.695) {
                cfrp_nom_vm = std::max(cfrp_nom_vm, vm);
            }
        }
    }

    // Bondline traction extraction: internal faces between aluminum and CFRP
    BondlineStats bond;
    double bond_peel_weighted = 0.0, bond_shear_weighted = 0.0;
    for (const auto& kv : face_elem_pair) {
        const auto& pair = kv.second;
        if (pair[0] < 0 || pair[1] < 0) continue;
        int ea = pair[0], eb = pair[1];
        bool mat_a = elem_is_al[ea], mat_b = elem_is_al[eb];
        if (mat_a == mat_b) continue;
        int e_al = mat_a ? ea : eb;
        const Node& cal = elem_centroids[e_al];
        if (!(cal.x >= 0.040 && cal.x <= 0.150 && cal.z >= 0.235 && cal.z <= 0.300 &&
              std::abs(std::abs(cal.y) - pylon_y) <= 0.022)) {
            continue;
        }
        const auto& elem = m_base.tet10_elements[e_al];
        // Recover face node ids from key (corner nodes sorted)
        int n0 = kv.first[0], n1 = kv.first[1], n2 = kv.first[2];
        const Node& p0 = m_base.nodes[n0];
        const Node& p1 = m_base.nodes[n1];
        const Node& p2 = m_base.nodes[n2];
        double ux = p1.x - p0.x, uy = p1.y - p0.y, uz = p1.z - p0.z;
        double vx = p2.x - p0.x, vy = p2.y - p0.y, vz = p2.z - p0.z;
        double nx = uy * vz - uz * vy;
        double ny = uz * vx - ux * vz;
        double nz = ux * vy - uy * vx;
        double norm = std::sqrt(nx * nx + ny * ny + nz * nz);
        if (norm < 1e-16) continue;
        nx /= norm; ny /= norm; nz /= norm;
        double area = 0.5 * norm;
        double fx = (p0.x + p1.x + p2.x) / 3.0;
        double fy = (p0.y + p1.y + p2.y) / 3.0;
        double fz = (p0.z + p1.z + p2.z) / 3.0;
        // Orient normal outward from aluminum element
        if ((fx - cal.x) * nx + (fy - cal.y) * ny + (fz - cal.z) * nz < 0.0) {
            nx = -nx; ny = -ny; nz = -nz;
        }
        const auto& s = sres.stresses[e_al];
        double tx = s.sigma_xx * nx + s.sigma_xy * ny + s.sigma_xz * nz;
        double ty = s.sigma_xy * nx + s.sigma_yy * ny + s.sigma_yz * nz;
        double tz = s.sigma_xz * nx + s.sigma_yz * ny + s.sigma_zz * nz;
        double peel = tx * nx + ty * ny + tz * nz;
        double t2 = tx * tx + ty * ty + tz * tz;
        double shear = std::sqrt(std::max(0.0, t2 - peel * peel));
        bond.faces++;
        bond.area_m2 += area;
        bond_peel_weighted += peel * area;
        bond_shear_weighted += shear * area;
        bond.peak_tensile_peel_mpa = std::max(bond.peak_tensile_peel_mpa, peel / 1e6);
        bond.peak_compressive_peel_mpa = std::min(bond.peak_compressive_peel_mpa, peel / 1e6);
        bond.peak_shear_mpa = std::max(bond.peak_shear_mpa, shear / 1e6);
    }
    if (bond.area_m2 > 0.0) {
        bond.mean_peel_mpa = bond_peel_weighted / bond.area_m2 / 1e6;
        bond.mean_shear_mpa = bond_shear_weighted / bond.area_m2 / 1e6;
    }

    // Clevis shear-bolt bearing stress: per upright, 2 bolts, equal shear sharing
    double bolt_force_N = 0.5 * std::sqrt(aero_fx_half * aero_fx_half +
                                          aero_fy_half * aero_fy_half +
                                          aero_fz_half * aero_fz_half);
    double bolt_d_m = 0.008;
    double tongue_t_m = 0.012;
    double cheek_t_m = 0.01075;
    double bearing_tongue_mpa = bolt_force_N / (bolt_d_m * tongue_t_m) / 1e6;
    double bearing_cheek_mpa = (0.5 * bolt_force_N) / (bolt_d_m * cheek_t_m) / 1e6;

    double al_nom_mpa = al_nom_vm / 1e6;
    double al_max_mpa = al_max_vm / 1e6;
    double cfrp_max_mpa = cfrp_max_vm / 1e6;
    double sf_al_nom = sigma_yield_al_pa / 1e6 / std::max(1e-6, al_nom_mpa);
    double sf_al_global = sigma_yield_al_pa / 1e6 / std::max(1e-6, al_max_mpa);
    double tip_mm = tip_abs_uz * 1e3;
    double mid_mm = mid_abs_uz * 1e3;
    bool fsi_valid = (tip_mm < 14.0) && (std::abs(tip_twist_deg) < 0.5);

    std::filesystem::path out_p(out_prefix);
    std::filesystem::create_directories(out_p.parent_path());
    vtk_export::write_vtu(out_prefix + ".vtu", m_struct, sres.displacement, sres.stresses);

    // Detailed element stress table for offline post-processing
    {
        std::ofstream ef(out_prefix + "_elements.csv");
        ef << "elem,x,y,z,material,sigma_xx,sigma_yy,sigma_zz,sigma_xy,sigma_yz,sigma_xz,von_mises\n";
        ef << std::setprecision(6);
        for (int e = 0; e < m_struct.num_tet10s(); ++e) {
            const auto& s = sres.stresses[e];
            const Node& c = elem_centroids[e];
            ef << e << "," << c.x << "," << c.y << "," << c.z << ","
               << (elem_is_al[e] ? "al" : "cfrp") << ","
               << s.sigma_xx << "," << s.sigma_yy << "," << s.sigma_zz << ","
               << s.sigma_xy << "," << s.sigma_yz << "," << s.sigma_xz << ","
               << s.von_mises << "\n";
        }
    }

    std::ofstream jf(out_prefix + "_summary.json");
    jf << std::setprecision(6)
       << "{\n"
       << "  \"msh_path\": \"" << msh_path << "\",\n"
       << "  \"nodes\": " << m_struct.num_nodes() << ",\n"
       << "  \"tet10_elements\": " << m_struct.num_tet10s() << ",\n"
       << "  \"dofs\": " << m_struct.num_dofs() << ",\n"
       << "  \"load_factor\": " << load_factor << ",\n"
       << "  \"pylon_y_m\": " << pylon_y << ",\n"
       << "  \"material_al\": \"7075-T6 E=71.7GPa nu=0.33 rho=2810 yield=503MPa\",\n"
       << "  \"material_cfrp\": \"quasi-isotropic E=70GPa nu=0.30 rho=1550\",\n"
       << "  \"full_mass_kg\": " << full_mass_kg << ",\n"
       << "  \"half_mass_cfrp_kg\": " << half_mass_cfrp << ",\n"
       << "  \"half_mass_al_kg\": " << half_mass_al << ",\n"
       << "  \"tip_deflection_mm\": " << tip_mm << ",\n"
       << "  \"midspan_deflection_mm\": " << mid_mm << ",\n"
       << "  \"midspan_uz_signed_mm\": " << mid_uz_signed * 1e3 << ",\n"
       << "  \"tip_twist_deg\": " << tip_twist_deg << ",\n"
       << "  \"midspan_twist_deg\": " << mid_twist_deg << ",\n"
       << "  \"al_max_von_mises_mpa\": " << al_max_mpa << ",\n"
       << "  \"al_nominal_von_mises_mpa\": " << al_nom_mpa << ",\n"
       << "  \"cfrp_max_von_mises_mpa\": " << cfrp_max_mpa << ",\n"
       << "  \"safety_factor_al_nominal\": " << sf_al_nom << ",\n"
       << "  \"safety_factor_al_global\": " << sf_al_global << ",\n"
       << "  \"root_fillet_peak_von_mises_mpa\": " << root_fillet_max_vm / 1e6 << ",\n"
       << "  \"root_fillet_peak_loc_m\": [" << root_fillet_peak_loc.x << ", "
       << root_fillet_peak_loc.y << ", " << root_fillet_peak_loc.z << "],\n"
       << "  \"pocket_corner_peak_von_mises_mpa\": " << pocket_corner_max_vm / 1e6 << ",\n"
       << "  \"pocket_corner_peak_loc_m\": [" << pocket_corner_peak_loc.x << ", "
       << pocket_corner_peak_loc.y << ", " << pocket_corner_peak_loc.z << "],\n"
       << "  \"al_global_peak_loc_m\": [" << al_global_peak_loc.x << ", "
       << al_global_peak_loc.y << ", " << al_global_peak_loc.z << "],\n"
       << "  \"mapped_half_aero_fx_N\": " << aero_fx_half << ",\n"
       << "  \"mapped_half_aero_fy_N\": " << aero_fy_half << ",\n"
       << "  \"mapped_half_aero_fz_N\": " << aero_fz_half << ",\n"
       << "  \"clevis_bolt_shear_force_N\": " << bolt_force_N << ",\n"
       << "  \"clevis_bolt_bearing_tongue_mpa\": " << bearing_tongue_mpa << ",\n"
       << "  \"clevis_bolt_bearing_cheek_mpa\": " << bearing_cheek_mpa << ",\n"
       << "  \"bondline_faces\": " << bond.faces << ",\n"
       << "  \"bondline_area_m2\": " << bond.area_m2 << ",\n"
       << "  \"bondline_mean_peel_mpa\": " << bond.mean_peel_mpa << ",\n"
       << "  \"bondline_peak_tensile_peel_mpa\": " << bond.peak_tensile_peel_mpa << ",\n"
       << "  \"bondline_peak_compressive_peel_mpa\": " << bond.peak_compressive_peel_mpa << ",\n"
       << "  \"bondline_mean_shear_mpa\": " << bond.mean_shear_mpa << ",\n"
       << "  \"bondline_peak_shear_mpa\": " << bond.peak_shear_mpa << ",\n"
       << "  \"bondline_allowable_shear_mpa\": 20.0,\n"
       << "  \"bondline_allowable_peel_mpa\": 15.0,\n"
       << "  \"one_way_fsi_valid\": " << (fsi_valid ? "true" : "false") << ",\n"
       << "  \"applied_force_N\": [" << F_app[0] << ", " << F_app[1] << ", " << F_app[2] << "],\n"
       << "  \"reaction_force_N\": [" << F_react[0] << ", " << F_react[1] << ", " << F_react[2] << "],\n"
       << "  \"applied_moment_Nm\": [" << M_app[0] << ", " << M_app[1] << ", " << M_app[2] << "],\n"
       << "  \"reaction_moment_Nm\": [" << M_react[0] << ", " << M_react[1] << ", " << M_react[2] << "],\n"
       << "  \"equilibrium_force_relative_residual\": " << equiv_f_res << ",\n"
       << "  \"equilibrium_moment_relative_residual\": " << equiv_m_res << ",\n"
       << "  \"solve_time_ms\": " << sres.solve_time_ms << "\n"
       << "}\n";

    std::cout << "Summary: mass=" << full_mass_kg << " kg, tip=" << tip_mm << " mm, mid="
              << mid_mm << " mm, tip_twist=" << tip_twist_deg << " deg, mid_twist="
              << mid_twist_deg << " deg, Al_max=" << al_max_mpa << " MPa, root_fillet="
              << root_fillet_max_vm / 1e6 << " MPa, pocket=" << pocket_corner_max_vm / 1e6
              << " MPa, bond_peel_mean=" << bond.mean_peel_mpa << " MPa, bond_shear_peak="
              << bond.peak_shear_mpa << " MPa, bearing_tongue=" << bearing_tongue_mpa
              << " MPa, FSI_valid=" << (fsi_valid ? "true" : "false") << "\n";
    return 0;
}
