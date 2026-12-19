#include "fea.hpp"
#include "gmsh_io.hpp"
#include "loads_3d.hpp"
#include "vtk_export.hpp"
#include <iostream>
#include <fstream>
#include <filesystem>
#include <iomanip>
#include <cmath>

// ==========================================================================
// 3D AEROSPACE LUG / CLEVIS BRACKET (T10 quadratic tetrahedra)
// Material: Aluminum 7075-T6 (E = 71.7 GPa, nu = 0.33, yield = 503 MPa)
// Load: Cosine bearing pressure p(theta) = p0 * cos(theta) in +x half of bore
//       Total tensile pull F = 15,000 N
// ==========================================================================

int main(int argc, char* argv[]) {
    std::string msh_path = (argc > 1) ? argv[1] : "cad/lug_bracket.msh";
    std::cout << "=== CrucibleFEA: 3D Aerospace Lug Bracket (T10) ===" << std::endl;

    Mesh m = gmsh_io::load_msh(msh_path);
    // Aluminum 7075-T6
    m.mat = { 71.7e9, 0.33, 2810.0, 0.016, 23.6e-6, 130.0, 960.0 };
    const double sigma_yield = 503.0e6;
    const double R_o = 0.025;
    const double R_i = 0.012;
    const double thickness = 0.016;
    const double cx_pin = 0.060;
    const double F_target = 15000.0;

    std::cout << "Loaded Gmsh T10 mesh: " << m.num_nodes() << " nodes, "
              << m.num_tet10s() << " T10 elements, " << m.num_dofs() << " DOFs" << std::endl;

    // Fix x = 0 base
    int fixed_count = 0;
    if (m.node_sets.count("fixed_base") && !m.node_sets["fixed_base"].empty()) {
        for (int nid : m.node_sets["fixed_base"]) {
            m.dirichlet.push_back({nid, 0, 0.0});
            m.dirichlet.push_back({nid, 1, 0.0});
            m.dirichlet.push_back({nid, 2, 0.0});
            ++fixed_count;
        }
    } else {
        for (int i = 0; i < m.num_nodes(); ++i) {
            if (std::abs(m.nodes[i].x) < 1e-6) {
                m.dirichlet.push_back({i, 0, 0.0});
                m.dirichlet.push_back({i, 1, 0.0});
                m.dirichlet.push_back({i, 2, 0.0});
                ++fixed_count;
            }
        }
    }
    std::cout << "Fixed base nodes: " << fixed_count << std::endl;

    // Apply cosine bearing pressure on +x half of pin bore:
    // F = integral_{-pi/2}^{pi/2} p0 * cos^2(theta) * R_i * t dtheta = p0 * (pi/2) * R_i * t
    // => p0 = 2 * F / (pi * R_i * t) = 4 * F / (pi * D * t)
    const double pi = std::acos(-1.0);
    const double p0 = (2.0 * F_target) / (pi * R_i * thickness);

    const auto& bore_faces = m.surface_sets.at("pin_bore");
    std::vector<std::vector<int>> loaded_faces;
    for (const auto& face : bore_faces) {
        double fx = 0.0;
        for (int nid : face) fx += m.nodes[nid].x;
        fx /= static_cast<double>(face.size());
        if (fx > cx_pin) loaded_faces.push_back(face);
    }

    // Orient each face normal radially outward from pin center into lug metal
    std::vector<std::vector<int>> outward_faces, inward_faces;
    for (const auto& face : loaded_faces) {
        Node pos;
        std::array<double, 3> n_hat;
        double j_area = 0.0;
        std::vector<double> N;
        loads_3d::eval_face_geometry(m, face, 1.0 / 3.0, 1.0 / 3.0, N, pos, n_hat, j_area);
        double dot_rad = n_hat[0] * (pos.x - cx_pin) + n_hat[1] * pos.y;
        if (dot_rad >= 0.0) outward_faces.push_back(face);
        else inward_faces.push_back(face);
    }

    auto bearing_p = [cx_pin, R_i, p0](const Node& pos, const std::array<double, 3>&) {
        double cos_th = (pos.x - cx_pin) / R_i;
        return (cos_th > 0.0) ? (p0 * cos_th) : 0.0;
    };
    loads_3d::apply_surface_pressure(m, outward_faces, bearing_p, false);
    loads_3d::apply_surface_pressure(m, inward_faces, bearing_p, true);

    double total_fx = 0.0;
    for (const auto& bc : m.neumann) {
        if (bc.dof == 0) total_fx += bc.value;
    }
    std::cout << "Integrated bearing load Fx = " << total_fx << " N (target " << F_target << " N)" << std::endl;

    fea::SolverConfig cfg;
    cfg.solver = has_eigen_backend() ? LinearSolverType::EIGEN_LDLT : LinearSolverType::CG;
    cfg.bc_mode = BCEnforcement::ELIMINATION;
    cfg.verbose = true;
    auto res = fea::solve(m, cfg);

    double max_ux = 0.0, max_vm = 0.0;
    for (int i = 0; i < m.num_nodes(); ++i) {
        max_ux = std::max(max_ux, std::abs(res.displacement[m.dof_index(i, 0)]));
    }
    for (const auto& st : res.stresses) {
        max_vm = std::max(max_vm, st.von_mises);
    }

    double net_area = (2.0 * R_o - 2.0 * R_i) * thickness;
    double sigma_net = total_fx / net_area;
    double k_tn = max_vm / sigma_net;
    double fos = sigma_yield / max_vm;

    std::cout << "\n--- Aerospace Lug Bracket Summary ---" << std::endl;
    std::cout << "Peak |ux|: " << max_ux * 1e3 << " mm" << std::endl;
    std::cout << "Net-section stress: " << sigma_net / 1e6 << " MPa" << std::endl;
    std::cout << "Peak Von Mises stress: " << max_vm / 1e6 << " MPa" << std::endl;
    std::cout << "Stress concentration factor K_tn: " << k_tn << std::endl;
    std::cout << "Factor of Safety (7075-T6, 503 MPa): " << fos << std::endl;

    std::string outdir = "output/lug_bracket/simulations";
    std::filesystem::create_directories(outdir);
    vtk_export::write_vtu(outdir + "/result.vtu", m, res.displacement, res.stresses);

    {
        std::ofstream f(outdir + "/meta.json");
        f << std::setprecision(6)
          << "{\n"
          << "  \"case\": \"lug_bracket\",\n"
          << "  \"nodes\": " << m.num_nodes() << ",\n"
          << "  \"elements\": " << m.num_tet10s() << ",\n"
          << "  \"dof\": " << m.num_dofs() << ",\n"
          << "  \"applied_load_n\": " << total_fx << ",\n"
          << "  \"max_ux_mm\": " << max_ux * 1e3 << ",\n"
          << "  \"sigma_net_mpa\": " << sigma_net / 1e6 << ",\n"
          << "  \"max_von_mises_mpa\": " << max_vm / 1e6 << ",\n"
          << "  \"scf_ktn\": " << k_tn << ",\n"
          << "  \"fos\": " << fos << ",\n"
          << "  \"solve_time_ms\": " << res.solve_time_ms << "\n"
          << "}\n";
    }

    // Export element centroids + Von Mises stress for 2D/3D report plotting
    {
        std::ofstream f(outdir + "/element_stress.json");
        f << "{\n  \"cx\": [";
        for (int e = 0; e < m.num_tet10s(); ++e) {
            double cx = 0.0;
            for (int k = 0; k < 4; ++k) cx += 0.25 * m.nodes[m.tet10_elements[e][k]].x;
            f << cx << (e + 1 < m.num_tet10s() ? ", " : "");
        }
        f << "],\n  \"cy\": [";
        for (int e = 0; e < m.num_tet10s(); ++e) {
            double cy = 0.0;
            for (int k = 0; k < 4; ++k) cy += 0.25 * m.nodes[m.tet10_elements[e][k]].y;
            f << cy << (e + 1 < m.num_tet10s() ? ", " : "");
        }
        f << "],\n  \"cz\": [";
        for (int e = 0; e < m.num_tet10s(); ++e) {
            double cz = 0.0;
            for (int k = 0; k < 4; ++k) cz += 0.25 * m.nodes[m.tet10_elements[e][k]].z;
            f << cz << (e + 1 < m.num_tet10s() ? ", " : "");
        }
        f << "],\n  \"von_mises_mpa\": [";
        for (int e = 0; e < m.num_tet10s(); ++e) {
            f << res.stresses[e].von_mises / 1e6 << (e + 1 < m.num_tet10s() ? ", " : "");
        }
        f << "]\n}\n";
    }

    std::cout << "Output written to " << outdir << "/" << std::endl;
    return 0;
}
