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

static std::vector<MappedFaceLoad> load_fsi_csv(const std::string& path) {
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
            out.push_back({vals[7], vals[8], vals[9], vals[6]});
        }
    }
    return out;
}

int main(int argc, char* argv[]) {
    if (argc < 4) {
        std::cerr << "Usage: FEA_GtWingFSI <msh_path> <fsi_loads_csv> <out_prefix> [pylon_y_m]\n";
        return 1;
    }
    std::string msh_path = argv[1];
    std::string csv_path = argv[2];
    std::string out_prefix = argv[3];
    double pylon_y = (argc >= 5) ? std::stod(argv[4]) : 0.340;

    std::cout << "=== CrucibleFEA: GT Swan-Neck Rear Wing One-Way FSI ===" << std::endl;
    Mesh m_base = gmsh_io::load_msh(msh_path);

    const Material mat_cfrp{70.0e9, 0.30, 1550.0, 0.01, 0.0, 0.0, 0.0};
    const Material mat_al{69.0e9, 0.33, 2700.0, 0.01, 0.0, 0.0, 0.0};
    m_base.mat = mat_cfrp;
    m_base.materials = {mat_cfrp, mat_al};
    m_base.element_material_ids.assign(m_base.num_tet10s(), 0);

    std::cout << "Loaded Gmsh T10 mesh: " << m_base.num_nodes() << " nodes, "
              << m_base.num_tet10s() << " T10 elements, " << m_base.num_dofs() << " DOFs\n";

    // Compute exact half-span & full-wing mass from Tet10 volumes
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

        bool is_al = (std::abs(c.y - pylon_y) <= 0.030) &&
                     ((c.z < 0.218) || (c.x < 0.002) ||
                      (c.x >= 0.002 && c.x <= 0.160 && c.z > 0.258 && std::abs(c.y - pylon_y) <= 0.018));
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
    auto mapped_loads = load_fsi_csv(csv_path);
    std::cout << "Loaded " << mapped_loads.size() << " mapped FSI face pressures\n";

    // Extract exterior T6 faces oriented outward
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

    Mesh m_struct = m_base;
    int wetted_count = 0;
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
        wetted_count++;
    }
    std::cout << "Applied mapped CFD pressure to " << wetted_count << " wetted T6 faces\n";

    // Gravity (-9.81 m/s^2 in -Z)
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

    // Post-process deflections, wingtip twist, and material-separated stresses
    double tip_uz_min = 1e9, tip_uz_max = -1e9, tip_abs_uz = 0.0;
    double mid_abs_uz = 0.0, mid_uz_signed = 0.0;
    double tip_le_x = 1e9, tip_te_x = -1e9, tip_le_uz = 0.0, tip_te_uz = 0.0;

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
        if (nd.y > 0.685 && nd.z > 0.20 && nd.z < 0.28) {
            if (nd.x < tip_le_x) { tip_le_x = nd.x; tip_le_uz = uz; }
            if (nd.x > tip_te_x) { tip_te_x = nd.x; tip_te_uz = uz; }
        }
        if (nd.y < 0.02) {
            if (std::abs(uz) > mid_abs_uz) {
                mid_abs_uz = std::abs(uz);
                mid_uz_signed = uz;
            }
        }
    }
    double tip_twist_deg = 0.0;
    if (tip_te_x - tip_le_x > 0.05) {
        tip_twist_deg = std::atan2(tip_te_uz - tip_le_uz, tip_te_x - tip_le_x) * 180.0 / M_PI;
    }

    double al_max_vm = 0.0, al_nom_vm = 0.0;
    double cfrp_max_vm = 0.0, cfrp_nom_vm = 0.0;
    for (int e = 0; e < m_struct.num_tet10s(); ++e) {
        double vm = sres.stresses[e].von_mises;
        const Node& c = elem_centroids[e];
        if (elem_is_al[e]) {
            al_max_vm = std::max(al_max_vm, vm);
            // Exclude 3 mm around Z=0 fixed base and Z=0.014 foot-pylon bonded seam
            if (c.z > 0.017 && c.z < 0.245) {
                al_nom_vm = std::max(al_nom_vm, vm);
            }
        } else {
            cfrp_max_vm = std::max(cfrp_max_vm, vm);
            if (c.y < 0.695) {
                cfrp_nom_vm = std::max(cfrp_nom_vm, vm);
            }
        }
    }

    double al_nom_mpa = al_nom_vm / 1e6;
    double al_max_mpa = al_max_vm / 1e6;
    double cfrp_max_mpa = cfrp_max_vm / 1e6;
    double sf_al_nom = 276.0 / std::max(1e-6, al_nom_mpa);
    double sf_al_global = 276.0 / std::max(1e-6, al_max_mpa);
    double tip_mm = tip_abs_uz * 1e3;
    double mid_mm = mid_abs_uz * 1e3;
    bool fsi_valid = (tip_mm < 14.0) && (std::abs(tip_twist_deg) < 0.5);

    std::filesystem::path out_p(out_prefix);
    std::filesystem::create_directories(out_p.parent_path());
    vtk_export::write_vtu(out_prefix + ".vtu", m_struct, sres.displacement, sres.stresses);

    std::ofstream jf(out_prefix + "_summary.json");
    jf << std::setprecision(6)
       << "{\n"
       << "  \"msh_path\": \"" << msh_path << "\",\n"
       << "  \"nodes\": " << m_struct.num_nodes() << ",\n"
       << "  \"tet10_elements\": " << m_struct.num_tet10s() << ",\n"
       << "  \"dofs\": " << m_struct.num_dofs() << ",\n"
       << "  \"full_mass_kg\": " << full_mass_kg << ",\n"
       << "  \"half_mass_cfrp_kg\": " << half_mass_cfrp << ",\n"
       << "  \"half_mass_al_kg\": " << half_mass_al << ",\n"
       << "  \"tip_deflection_mm\": " << tip_mm << ",\n"
       << "  \"midspan_deflection_mm\": " << mid_mm << ",\n"
       << "  \"midspan_uz_signed_mm\": " << mid_uz_signed * 1e3 << ",\n"
       << "  \"tip_twist_deg\": " << tip_twist_deg << ",\n"
       << "  \"al_max_von_mises_mpa\": " << al_max_mpa << ",\n"
       << "  \"al_nominal_von_mises_mpa\": " << al_nom_mpa << ",\n"
       << "  \"cfrp_max_von_mises_mpa\": " << cfrp_max_mpa << ",\n"
       << "  \"safety_factor_al_nominal\": " << sf_al_nom << ",\n"
       << "  \"safety_factor_al_global\": " << sf_al_global << ",\n"
       << "  \"one_way_fsi_valid\": " << (fsi_valid ? "true" : "false") << ",\n"
       << "  \"solve_time_ms\": " << sres.solve_time_ms << "\n"
       << "}\n";

    std::cout << "Summary: mass=" << full_mass_kg << " kg, tip=" << tip_mm << " mm, mid="
              << mid_mm << " mm, twist=" << tip_twist_deg << " deg, Al_nom="
              << al_nom_mpa << " MPa (SF=" << sf_al_nom << "), FSI_valid="
              << (fsi_valid ? "true" : "false") << "\n";
    return 0;
}
