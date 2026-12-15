#include "fea.hpp"
#include "dynamics.hpp"
#include "gmsh_io.hpp"
#include "loads_3d.hpp"
#include "thermal_3d.hpp"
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
// 3D SPACECRAFT STAR TRACKER BIPOD FLEXURE MOUNT (Ti-6Al-4V, T10)
// Loadcase 1: 15g axial (-Z) + 6g lateral (+X) launch + 2.5 kg payload inertia
// Loadcase 2: 3D T10 modal analysis (first 6 natural frequencies & mode shapes)
// Loadcase 3: On-orbit bus thermal distortion (+60 K Al bus CTE expansion)
// ==========================================================================

int main(int argc, char* argv[]) {
    std::string msh_path = (argc > 1) ? argv[1] : "cad/bipod_flexure.msh";
    std::cout << "=== CrucibleFEA: Spacecraft Bipod Flexure Mount (Ti-6Al-4V, T10) ===" << std::endl;

    Mesh m_base = gmsh_io::load_msh(msh_path);
    // Ti-6Al-4V (Grade 5)
    m_base.mat = { 113.8e9, 0.342, 4430.0, 0.01, 8.6e-6, 6.7, 526.0 };
    m_base.T_ref = 293.0;
    const double sigma_yield_ti = 880.0e6;
    const double z_top = 0.062;

    std::cout << "Loaded Gmsh T10 mesh: " << m_base.num_nodes() << " nodes, "
              << m_base.num_tet10s() << " T10 elements, " << m_base.num_dofs() << " DOFs" << std::endl;

    // Identify bus pad nodes (z == 0) and top optical ring nodes (z == 0.067)
    std::vector<int> bus_pad_nodes;
    std::vector<int> top_ring_nodes;
    for (int i = 0; i < m_base.num_nodes(); ++i) {
        if (m_base.nodes[i].z < 2e-4) bus_pad_nodes.push_back(i);
        if (std::abs(m_base.nodes[i].z - z_top) < 2e-4) top_ring_nodes.push_back(i);
    }

    // Extract exterior T6 faces at z == z_top
    std::map<std::array<int, 3>, int> face_tet_count;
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
        }
    }

    std::vector<std::vector<int>> top_ring_faces;
    for (const auto& face : m_base.surface_sets.at("boundary_faces")) {
        if (face.size() < 6) continue;
        std::array<int, 3> key = { face[0], face[1], face[2] };
        std::sort(key.begin(), key.end());
        if (face_tet_count[key] != 1) continue;
        bool on_top = true;
        for (int k = 0; k < 3; ++k) {
            if (std::abs(m_base.nodes[face[k]].z - z_top) > 2e-4) {
                on_top = false;
                break;
            }
        }
        if (on_top) top_ring_faces.push_back(face);
    }

    // Compute exact top ring area using TriGauss6
    double top_area = 0.0;
    {
        double gu[6], gv[6], gw[6];
        loads_3d::TriGauss6::points(gu, gv, gw);
        std::vector<double> N;
        for (const auto& face : top_ring_faces) {
            for (int g = 0; g < loads_3d::TriGauss6::NGP; ++g) {
                Node pos;
                std::array<double, 3> n_hat;
                double j_area = 0.0;
                loads_3d::eval_face_geometry(m_base, face, gu[g], gv[g], N, pos, n_hat, j_area);
                top_area += j_area * gw[g];
            }
        }
    }
    std::cout << "Bus pad nodes: " << bus_pad_nodes.size()
              << ", Top ring nodes: " << top_ring_nodes.size()
              << ", Top ring faces: " << top_ring_faces.size()
              << " (area=" << top_area * 1e4 << " cm^2)" << std::endl;

    // ------------------------------------------------------------------
    // Loadcase 1: 15g Axial + 6g Lateral Launch Qualification
    // ------------------------------------------------------------------
    Mesh m_launch = m_base;
    for (int nid : bus_pad_nodes) {
        m_launch.dirichlet.push_back({nid, 0, 0.0});
        m_launch.dirichlet.push_back({nid, 1, 0.0});
        m_launch.dirichlet.push_back({nid, 2, 0.0});
    }
    const double g0 = 9.81;
    const std::array<double, 3> accel = { 6.0 * g0, 0.0, -15.0 * g0 };
    loads_3d::apply_body_force(m_launch, accel);

    const double m_payload = 2.5;
    const std::array<double, 3> payload_traction = {
        m_payload * accel[0] / top_area,
        m_payload * accel[1] / top_area,
        m_payload * accel[2] / top_area
    };
    loads_3d::apply_surface_traction(m_launch, top_ring_faces, payload_traction);

    fea::SolverConfig cfg;
    cfg.solver = has_eigen_backend() ? LinearSolverType::EIGEN_LDLT : LinearSolverType::CG;
    cfg.bc_mode = BCEnforcement::ELIMINATION;
    cfg.verbose = true;
    auto launch_res = fea::solve(m_launch, cfg);

    double launch_max_disp = 0.0, launch_max_vm = 0.0;
    for (int i = 0; i < m_launch.num_nodes(); ++i) {
        double ux = launch_res.displacement[m_launch.dof_index(i, 0)];
        double uy = launch_res.displacement[m_launch.dof_index(i, 1)];
        double uz = launch_res.displacement[m_launch.dof_index(i, 2)];
        launch_max_disp = std::max(launch_max_disp, std::sqrt(ux * ux + uy * uy + uz * uz));
    }
    for (const auto& st : launch_res.stresses) {
        launch_max_vm = std::max(launch_max_vm, st.von_mises);
    }
    double launch_fos = sigma_yield_ti / std::max(1.0, launch_max_vm);

    // ------------------------------------------------------------------
    // Loadcase 2: 3D T10 Modal Analysis
    // ------------------------------------------------------------------
    Mesh m_modal = m_base;
    for (int nid : bus_pad_nodes) {
        m_modal.dirichlet.push_back({nid, 0, 0.0});
        m_modal.dirichlet.push_back({nid, 1, 0.0});
        m_modal.dirichlet.push_back({nid, 2, 0.0});
    }
    auto K_modal = fea::assemble(m_modal, IntegrationType::FULL).to_csr();
    auto modal_res = dynamics::modal_analysis(m_modal, K_modal, 6, 60, 1e-6);

    // ------------------------------------------------------------------
    // Loadcase 3: On-Orbit Bus Thermal Distortion Isolation (dT_bus = +60 K)
    // ------------------------------------------------------------------
    std::vector<thermal::ThermalDirichletBC> t_bcs;
    for (int nid : bus_pad_nodes) t_bcs.push_back({nid, 353.0});
    for (int nid : top_ring_nodes) t_bcs.push_back({nid, 293.0});
    auto tres = thermal_3d::solve_thermal_3d(m_base, t_bcs);
    if (!tres.success) {
        std::cerr << "Thermal 3D solve failed\n";
        return 1;
    }

    Mesh m_therm = m_base;
    m_therm.temperature = tres.temperature;
    const double alpha_al_bus = 23.0e-6;
    const double dT_bus = 60.0;
    for (int nid : bus_pad_nodes) {
        m_therm.dirichlet.push_back({nid, 0, alpha_al_bus * dT_bus * m_therm.nodes[nid].x});
        m_therm.dirichlet.push_back({nid, 1, alpha_al_bus * dT_bus * m_therm.nodes[nid].y});
        m_therm.dirichlet.push_back({nid, 2, 0.0});
    }
    auto therm_res = fea::solve(m_therm, cfg);

    double therm_max_vm = 0.0;
    for (const auto& st : therm_res.stresses) {
        therm_max_vm = std::max(therm_max_vm, st.von_mises);
    }

    // Least-squares plane fit uz(x, y) = a*x + b*y + c on top_ring_nodes
    double s_xx = 0.0, s_yy = 0.0, s_xy = 0.0, s_xz = 0.0, s_yz = 0.0, s_z = 0.0;
    double mean_x = 0.0, mean_y = 0.0;
    for (int nid : top_ring_nodes) {
        mean_x += m_therm.nodes[nid].x;
        mean_y += m_therm.nodes[nid].y;
        s_z += therm_res.displacement[m_therm.dof_index(nid, 2)];
    }
    const double n_top = static_cast<double>(top_ring_nodes.size());
    mean_x /= n_top;
    mean_y /= n_top;
    double piston_m = s_z / n_top;

    for (int nid : top_ring_nodes) {
        double dx = m_therm.nodes[nid].x - mean_x;
        double dy = m_therm.nodes[nid].y - mean_y;
        double dz = therm_res.displacement[m_therm.dof_index(nid, 2)] - piston_m;
        s_xx += dx * dx;
        s_yy += dy * dy;
        s_xy += dx * dy;
        s_xz += dx * dz;
        s_yz += dy * dz;
    }
    double det_p = s_xx * s_yy - s_xy * s_xy;
    double tilt_x = (det_p > 1e-20) ? (s_yy * s_xz - s_xy * s_yz) / det_p : 0.0;
    double tilt_y = (det_p > 1e-20) ? (-s_xy * s_xz + s_xx * s_yz) / det_p : 0.0;
    double tilt_urad = std::hypot(tilt_x, tilt_y) * 1e6;

    std::cout << "\n--- Bipod Flexure Mount Summary ---" << std::endl;
    std::cout << "Launch 15g/-Z + 6g/+X: max_disp=" << launch_max_disp * 1e3
              << " mm, max_VM=" << launch_max_vm / 1e6 << " MPa (FoS=" << launch_fos << ")" << std::endl;
    std::cout << "Modal f1=" << modal_res.frequencies_hz[0]
              << " Hz, f2=" << modal_res.frequencies_hz[1]
              << " Hz, f3=" << modal_res.frequencies_hz[2] << " Hz" << std::endl;
    std::cout << "Thermal isolation (+60 K Al bus): piston=" << piston_m * 1e6
              << " um, tilt=" << tilt_urad << " urad, max_VM="
              << therm_max_vm / 1e6 << " MPa" << std::endl;

    std::string outdir = "output/bipod_flexure/simulations";
    std::filesystem::create_directories(outdir);
    vtk_export::write_vtu(outdir + "/result.vtu", m_launch, launch_res.displacement,
                          launch_res.stresses, tres.temperature);

    {
        std::ofstream f(outdir + "/modes.json");
        f << std::setprecision(6) << "{\n  \"frequencies_hz\": [";
        for (int j = 0; j < modal_res.num_modes; ++j) {
            f << modal_res.frequencies_hz[j] << (j + 1 < modal_res.num_modes ? ", " : "");
        }
        f << "],\n  \"mode_shapes\": [\n";
        int export_modes = std::min(4, modal_res.num_modes);
        for (int j = 0; j < export_modes; ++j) {
            f << "    [";
            for (size_t k = 0; k < modal_res.mode_shapes[j].size(); ++k) {
                f << modal_res.mode_shapes[j][k]
                  << (k + 1 < modal_res.mode_shapes[j].size() ? "," : "");
            }
            f << "]" << (j + 1 < export_modes ? "," : "") << "\n";
        }
        f << "  ]\n}\n";
    }

    {
        std::ofstream f(outdir + "/meta.json");
        f << std::setprecision(6)
          << "{\n"
          << "  \"case\": \"bipod_flexure\",\n"
          << "  \"nodes\": " << m_base.num_nodes() << ",\n"
          << "  \"elements\": " << m_base.num_tet10s() << ",\n"
          << "  \"dof\": " << m_base.num_dofs() << ",\n"
          << "  \"launch_max_disp_mm\": " << launch_max_disp * 1e3 << ",\n"
          << "  \"launch_max_vm_mpa\": " << launch_max_vm / 1e6 << ",\n"
          << "  \"launch_fos\": " << launch_fos << ",\n"
          << "  \"frequencies_hz\": ["
          << modal_res.frequencies_hz[0] << ", "
          << modal_res.frequencies_hz[1] << ", "
          << modal_res.frequencies_hz[2] << ", "
          << modal_res.frequencies_hz[3] << ", "
          << modal_res.frequencies_hz[4] << ", "
          << modal_res.frequencies_hz[5] << "],\n"
          << "  \"thermal_piston_um\": " << piston_m * 1e6 << ",\n"
          << "  \"thermal_tilt_urad\": " << tilt_urad << ",\n"
          << "  \"thermal_max_vm_mpa\": " << therm_max_vm / 1e6 << ",\n"
          << "  \"launch_time_ms\": " << launch_res.solve_time_ms << "\n"
          << "}\n";
    }

    return 0;
}
