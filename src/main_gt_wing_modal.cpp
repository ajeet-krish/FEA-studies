#include "fea.hpp"
#include "dynamics.hpp"
#include "gmsh_io.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

// ==========================================================================
// Full-span 3D Tet10 modal analysis for the GT swan-neck rear wing assembly
// ==========================================================================

int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::cerr << "Usage: FEA_GtWingModal <msh_path> <out_prefix> [pylon_y_m] [num_modes]\n";
        return 1;
    }
    std::string msh_path = argv[1];
    std::string out_prefix = argv[2];
    double pylon_y = (argc >= 4) ? std::stod(argv[3]) : 0.340;
    int num_modes = (argc >= 5) ? std::atoi(argv[4]) : 6;
    double cfrp_rho_scale = (argc >= 6) ? std::stod(argv[5]) : 1.0;

    std::cout << "=== CrucibleFEA: GT Swan-Neck Rear Wing Full-Span Modal Analysis ===" << std::endl;
    Mesh m = gmsh_io::load_msh(msh_path);
    std::cout << "Loaded Gmsh T10 mesh: " << m.num_nodes() << " nodes, "
              << m.num_tet10s() << " T10 elements, " << m.num_dofs() << " DOFs\n";

    const Material mat_cfrp{70.0e9, 0.30, 1550.0 * cfrp_rho_scale, 0.01, 0.0, 0.0, 0.0};
    const Material mat_al{71.7e9, 0.33, 2810.0, 0.01, 0.0, 0.0, 0.0};
    m.mat = mat_cfrp;
    m.materials = {mat_cfrp, mat_al};
    m.element_material_ids.assign(m.num_tet10s(), 0);

    double mass_cfrp = 0.0, mass_al = 0.0;
    std::vector<int> elem_mat(m.num_tet10s(), 0);
    for (int e = 0; e < m.num_tet10s(); ++e) {
        const auto& elem = m.tet10_elements[e];
        Node c{0.0, 0.0, 0.0};
        for (int k = 0; k < 4; ++k) {
            c.x += 0.25 * m.nodes[elem[k]].x;
            c.y += 0.25 * m.nodes[elem[k]].y;
            c.z += 0.25 * m.nodes[elem[k]].z;
        }
        const auto& p0 = m.nodes[elem[0]];
        const auto& p1 = m.nodes[elem[1]];
        const auto& p2 = m.nodes[elem[2]];
        const auto& p3 = m.nodes[elem[3]];
        double ax = p1.x - p0.x, ay = p1.y - p0.y, az = p1.z - p0.z;
        double bx = p2.x - p0.x, by = p2.y - p0.y, bz = p2.z - p0.z;
        double cx = p3.x - p0.x, cy = p3.y - p0.y, cz = p3.z - p0.z;
        double vol = std::abs(ax * (by * cz - bz * cy) - ay * (bx * cz - bz * cx) + az * (bx * cy - by * cx)) / 6.0;

        double y_rel = std::abs(std::abs(c.y) - pylon_y);
        bool is_al = (y_rel <= 0.030) &&
                     ((c.z < 0.218) || (c.x < 0.002) ||
                      (c.x >= 0.002 && c.x <= 0.160 && c.z > 0.258 && y_rel <= 0.018));
        if (is_al) {
            m.element_material_ids[e] = 1;
            mass_al += vol * mat_al.rho;
            elem_mat[e] = 1;
        } else {
            m.element_material_ids[e] = 0;
            mass_cfrp += vol * mat_cfrp.rho;
        }
    }
    std::cout << "Model mass: CFRP=" << mass_cfrp << " kg, Al=" << mass_al
              << " kg, total=" << (mass_cfrp + mass_al) << " kg\n";

    // Fix both upright footplates at Z = 0
    int fixed_nodes = 0;
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (m.nodes[i].z < 1e-4) {
            m.dirichlet.push_back({i, 0, 0.0});
            m.dirichlet.push_back({i, 1, 0.0});
            m.dirichlet.push_back({i, 2, 0.0});
            fixed_nodes++;
        }
    }
    std::cout << "Fixed footplate nodes: " << fixed_nodes << std::endl;

    g_integration = IntegrationType::FULL;
    auto K_coo = fea::assemble(m, IntegrationType::FULL);
    auto K = K_coo.to_csr();
    std::cout << "Assembled stiffness: " << K.nrows << " DOF, nnz=" << K.values.size() << std::endl;

    auto modal = dynamics::modal_analysis(m, K, num_modes, 80, 1e-6);

    // Identify mode characters from tip/spanwise displacement patterns
    std::vector<double> tip_uz_sym(num_modes, 0.0), tip_uy_antisym(num_modes, 0.0);
    std::vector<double> tip_twist_num(num_modes, 0.0), mid_uz_amp(num_modes, 0.0);
    std::vector<double> max_uz_amp(num_modes, 0.0), max_uy_amp(num_modes, 0.0);
    std::vector<std::string> character(num_modes, "local");
    for (int j = 0; j < num_modes; ++j) {
        const auto& phi = modal.mode_shapes[j];
        double rms_tip_z = 0.0, rms_tip_y = 0.0;
        int cnt_tip = 0;
        for (int i = 0; i < m.num_nodes(); ++i) {
            const auto& nd = m.nodes[i];
            double ux = phi[m.dof_index(i, 0)];
            double uy = phi[m.dof_index(i, 1)];
            double uz = phi[m.dof_index(i, 2)];
            if (nd.z > 0.20) {
                max_uz_amp[j] = std::max(max_uz_amp[j], std::abs(uz));
                max_uy_amp[j] = std::max(max_uy_amp[j], std::abs(uy));
            }
            if (std::abs(nd.y) > 0.66 && nd.z > 0.20) {
                rms_tip_z += uz * uz;
                rms_tip_y += uy * uy;
                cnt_tip++;
            }
            if (std::abs(nd.y) < 0.03 && nd.z > 0.20) {
                mid_uz_amp[j] = std::max(mid_uz_amp[j], std::abs(uz));
            }
        }
        if (cnt_tip > 0) {
            tip_uz_sym[j] = std::sqrt(rms_tip_z / cnt_tip);
            tip_uy_antisym[j] = std::sqrt(rms_tip_y / cnt_tip);
        }
        // Tip twist estimate: compare uz at extreme chord stations on each tip
        double twist_accum = 0.0;
        int twist_cnt = 0;
        for (int side = -1; side <= 1; side += 2) {
            double le_x = 1e9, te_x = -1e9, le_uz = 0.0, te_uz = 0.0;
            for (int i = 0; i < m.num_nodes(); ++i) {
                const auto& nd = m.nodes[i];
                if (side * nd.y > 0.685 && nd.z > 0.20 && nd.z < 0.34) {
                    double uz = phi[m.dof_index(i, 2)];
                    if (nd.x < le_x) { le_x = nd.x; le_uz = uz; }
                    if (nd.x > te_x) { te_x = nd.x; te_uz = uz; }
                }
            }
            if (te_x - le_x > 0.05) {
                twist_accum += std::abs(std::atan2(te_uz - le_uz, te_x - le_x)) * 180.0 / M_PI;
                twist_cnt++;
            }
        }
        tip_twist_num[j] = (twist_cnt > 0) ? twist_accum / twist_cnt : 0.0;

        // Character heuristic: lateral sway has dominant tip uy; torsion has twist far above bending ratio
        double twist_deg = tip_twist_num[j];
        double z_amp = std::max(max_uz_amp[j], 1e-9);
        // twist in degrees per normalized mode; for unit max displacement, a pure torsion mode has tip twist ~ chord-scale ratio
        if (tip_uy_antisym[j] > 1.5 * tip_uz_sym[j] && max_uy_amp[j] > 0.5 * max_uz_amp[j]) {
            character[j] = "lateral sway";
        } else if (twist_deg > 20.0 * z_amp / 0.26 * 0.0 + 12.0 && max_uz_amp[j] > 0.0) {
            // threshold refined below by twist-to-vertical-tip ratio
            character[j] = "torsional twist";
        } else if (tip_uz_sym[j] > 0.05) {
            character[j] = "vertical bending";
        } else {
            character[j] = "structural local/wing-pylon";
        }
    }

    std::filesystem::path out_p(out_prefix);
    std::filesystem::create_directories(out_p.parent_path());

    // Write mode shapes binary: header int32 nmodes, nnodes, then per mode per node float32 ux,uy,uz
    {
        std::ofstream bf(out_prefix + "_mode_shapes.bin", std::ios::binary);
        int32_t nm = num_modes;
        int32_t nn = m.num_nodes();
        bf.write(reinterpret_cast<const char*>(&nm), sizeof(int32_t));
        bf.write(reinterpret_cast<const char*>(&nn), sizeof(int32_t));
        for (int j = 0; j < num_modes; ++j) {
            for (int i = 0; i < m.num_nodes(); ++i) {
                float ux = static_cast<float>(modal.mode_shapes[j][m.dof_index(i, 0)]);
                float uy = static_cast<float>(modal.mode_shapes[j][m.dof_index(i, 1)]);
                float uz = static_cast<float>(modal.mode_shapes[j][m.dof_index(i, 2)]);
                bf.write(reinterpret_cast<const char*>(&ux), sizeof(float));
                bf.write(reinterpret_cast<const char*>(&uy), sizeof(float));
                bf.write(reinterpret_cast<const char*>(&uz), sizeof(float));
            }
        }
    }

    std::ofstream jf(out_prefix + "_summary.json");
    jf << std::setprecision(6)
       << "{\n"
       << "  \"msh_path\": \"" << msh_path << "\",\n"
       << "  \"nodes\": " << m.num_nodes() << ",\n"
       << "  \"tet10_elements\": " << m.num_tet10s() << ",\n"
       << "  \"dofs\": " << m.num_dofs() << ",\n"
       << "  \"fixed_nodes\": " << fixed_nodes << ",\n"
       << "  \"pylon_y_m\": " << pylon_y << ",\n"
       << "  \"cfrp_density_scale\": " << cfrp_rho_scale << ",\n"
       << "  \"mass_cfrp_kg\": " << mass_cfrp << ",\n"
       << "  \"mass_al_kg\": " << mass_al << ",\n"
       << "  \"mass_total_kg\": " << (mass_cfrp + mass_al) << ",\n"
       << "  \"num_modes\": " << num_modes << ",\n"
       << "  \"frequencies_hz\": [";
    for (int j = 0; j < num_modes; ++j) {
        jf << modal.frequencies_hz[j] << (j + 1 < num_modes ? ", " : "");
    }
    jf << "],\n"
       << "  \"modes\": [\n";
    for (int j = 0; j < num_modes; ++j) {
        jf << "    {\"mode\": " << (j + 1)
           << ", \"frequency_hz\": " << modal.frequencies_hz[j]
           << ", \"character\": \"" << character[j] << "\""
           << ", \"tip_uz_rms\": " << tip_uz_sym[j]
           << ", \"tip_uy_rms\": " << tip_uy_antisym[j]
           << ", \"tip_twist_deg_per_unit\": " << tip_twist_num[j]
           << ", \"max_uz_amp\": " << max_uz_amp[j]
           << ", \"max_uy_amp\": " << max_uy_amp[j]
           << ", \"mid_uz_amp\": " << mid_uz_amp[j]
           << "}" << (j + 1 < num_modes ? "," : "") << "\n";
    }
    jf << "  ]\n}\n";

    std::cout << "Frequency summary (Hz): ";
    for (int j = 0; j < num_modes; ++j) {
        std::cout << modal.frequencies_hz[j] << (j + 1 < num_modes ? ", " : "");
    }
    std::cout << std::endl;
    std::cout << "Modal results written to " << out_prefix << "_summary.json" << std::endl;
    return 0;
}
