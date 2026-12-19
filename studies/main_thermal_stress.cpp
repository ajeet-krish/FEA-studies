#include "fea.hpp"
#include "thermal.hpp"
#include <iostream>
#include <filesystem>
#include <cmath>

// ==========================================================================
// THERMAL STRESS COUPLING -- Cantilever beam with temperature gradient
// Linear temperature gradient: T_hot=400K at bottom, T_cold=300K at top
// Fixed at left end. Thermal expansion causes bending.
// Coupled workflow:
//   1. Solve thermal problem: T(x,y) = T_cold + (T_hot - T_cold) * y/H
//   2. Use temperature field as thermal load in structural solver
// Domain: L=1.0m, H=0.25m
// Mesh: 32x8
// Material: Steel, E=200GPa, nu=0.3, alpha=12e-6 /K, k=45 W/mK, t=0.01m
// ==========================================================================

int main(int argc, char* argv[]) {
    int nx = 32, ny = 8;
    if (argc > 1) nx = std::atoi(argv[1]);
    ny = std::max(2, nx / 4);

    g_nx = nx;
    g_ny = ny;
    g_case = CaseType::THERMAL_STRESS;

    std::cout << "=== FEA-2D: Thermal Stress Coupling ===" << std::endl;
    std::cout << "Mesh: " << nx << "x" << ny << std::endl;

    double L = 1.0;
    double H = 0.25;
    double T_hot = 400.0;
    double T_cold = 300.0;
    double t = 0.01;

    // =====================================================================
    // Step 1: Solve thermal problem
    // =====================================================================
    std::cout << "\n--- Step 1: Thermal Solve ---" << std::endl;

    auto m_thermal = mesh::generate_structured_quad(L, H, nx, ny);
    m_thermal.mat = Material::steel();
    m_thermal.mat.k = 45.0;
    m_thermal.mat.t = t;

    // Thermal BCs: T=400K at y=0, T=300K at y=H
    std::vector<thermal::ThermalDirichletBC> thermal_dirichlet;
    std::vector<thermal::ThermalNeumannBC> thermal_neumann;
    std::vector<thermal::ThermalRobinBC> thermal_robin;
    std::vector<double> heat_gen;

    double tol = 1e-10;
    for (int i = 0; i < m_thermal.num_nodes(); ++i) {
        if (std::abs(m_thermal.nodes[i].y) < tol) {
            thermal_dirichlet.push_back({i, T_hot});
        }
        if (std::abs(m_thermal.nodes[i].y - H) < tol) {
            thermal_dirichlet.push_back({i, T_cold});
        }
    }

    std::cout << "Thermal Dirichlet BCs: " << thermal_dirichlet.size() << std::endl;

    auto thermal_result = thermal::solve_thermal(
        m_thermal.nodes, m_thermal.quad_elements, m_thermal.mat, t,
        thermal_dirichlet, thermal_neumann, thermal_robin, heat_gen);

    if (!thermal_result.success) {
        std::cerr << "Thermal solve failed: " << thermal_result.error_message << std::endl;
        return 1;
    }

    std::cout << "Thermal CG iterations: " << thermal_result.cg_iterations << std::endl;
    std::cout << "Thermal solve time: " << std::fixed << std::setprecision(1)
              << thermal_result.solve_time_ms << " ms" << std::endl;

    // Report thermal validation
    double T_bottom_fea = 0.0, T_top_fea = 0.0;
    int bottom_count = 0, top_count = 0;
    for (int i = 0; i < m_thermal.num_nodes(); ++i) {
        if (std::abs(m_thermal.nodes[i].y) < tol) {
            T_bottom_fea += thermal_result.temperature[i];
            ++bottom_count;
        }
        if (std::abs(m_thermal.nodes[i].y - H) < tol) {
            T_top_fea += thermal_result.temperature[i];
            ++top_count;
        }
    }
    if (bottom_count > 0) T_bottom_fea /= bottom_count;
    if (top_count > 0) T_top_fea /= top_count;

    std::cout << "T at y=0 (bottom): FEA = " << T_bottom_fea << " K (expected " << T_hot << " K)" << std::endl;
    std::cout << "T at y=H (top): FEA = " << T_top_fea << " K (expected " << T_cold << " K)" << std::endl;

    // =====================================================================
    // Step 2: Structural solve with thermal loading
    // =====================================================================
    std::cout << "\n--- Step 2: Structural Solve ---" << std::endl;

    g_case = CaseType::CANTILEVER;

    auto m_struct = mesh::generate_structured_quad(L, H, nx, ny);
    m_struct.mat = Material::steel();
    m_struct.mat.t = t;
    m_struct.mat.alpha = 12.0e-6;
    m_struct.plane = PlaneType::STRESS;

    // Set temperature field on structural mesh
    m_struct.temperature = thermal_result.temperature;
    m_struct.T_ref = 300.0;  // reference temperature

    // Structural BCs: fixed at x=0
    for (int j = 0; j <= ny; ++j) {
        int node = j * (nx + 1);
        m_struct.dirichlet.push_back({node, 0, 0.0});
        m_struct.dirichlet.push_back({node, 1, 0.0});
    }

    // No external forces (pure thermal loading)
    std::cout << "Structural Dirichlet BCs: " << m_struct.dirichlet.size() << std::endl;

    auto struct_result = fea::solve(m_struct, true);

    std::cout << "Structural CG iterations: " << struct_result.cg_iterations << std::endl;
    std::cout << "Structural solve time: " << std::fixed << std::setprecision(1)
              << struct_result.solve_time_ms << " ms" << std::endl;

    // =====================================================================
    // Validation
    // =====================================================================
    std::cout << "\n--- Validation ---" << std::endl;

    // Check that thermal stress causes bending (non-zero u_y at tip)
    int tip_node = ny * (nx + 1) + nx;
    double tip_uy = struct_result.displacement[dof_index(tip_node, 1)];
    double tip_ux = struct_result.displacement[dof_index(tip_node, 0)];

    std::cout << "Tip displacement: ux = " << tip_ux << " m, uy = " << tip_uy << " m" << std::endl;

    if (std::abs(tip_uy) > 1e-12) {
        std::cout << "PASS: Non-zero vertical displacement at tip (thermal bending confirmed)" << std::endl;
    } else {
        std::cout << "FAIL: Zero vertical displacement at tip" << std::endl;
    }

    // The stress should be primarily sigma_xx due to constrained thermal expansion
    double max_sigma_xx = 0.0;
    double max_sigma_yy = 0.0;
    for (const auto& s : struct_result.stresses) {
        if (std::abs(s.sigma_xx) > max_sigma_xx) max_sigma_xx = std::abs(s.sigma_xx);
        if (std::abs(s.sigma_yy) > max_sigma_yy) max_sigma_yy = std::abs(s.sigma_yy);
    }
    std::cout << "Max |sigma_xx|: " << max_sigma_xx << " Pa" << std::endl;
    std::cout << "Max |sigma_yy|: " << max_sigma_yy << " Pa" << std::endl;

    // Energy balance
    double U = fea::compute_strain_energy(struct_result.K_csr, struct_result.displacement);
    double W = fea::compute_work_done(struct_result.f, struct_result.displacement);
    std::cout << "Energy balance: U=" << U << ", W=" << W
              << ", error=" << std::abs(U - W) / (std::abs(W) + 1e-30) * 100.0 << "%" << std::endl;

    // =====================================================================
    // Output
    // =====================================================================
    g_case = CaseType::THERMAL_STRESS;

    std::string outdir = "output/thermal_stress/simulations";
    std::filesystem::create_directories(outdir);

    postprocess::write_mesh_json(outdir + "/mesh.json", m_struct);
    postprocess::write_temperature_json(outdir + "/temperature.json",
                                        m_thermal.nodes, thermal_result.temperature);
    postprocess::write_displacement_json(outdir + "/displacement.json",
                                         m_struct, struct_result.displacement);
    postprocess::write_stress_json(outdir + "/stress.json",
                                   m_struct, struct_result.stresses);
    postprocess::write_thermal_meta_json(outdir + "/meta.json",
                                         m_struct.num_nodes(), m_struct.num_quads(),
                                         45.0, T_cold, T_hot,
                                         thermal_result.solve_time_ms + struct_result.solve_time_ms,
                                         thermal_result.cg_iterations + struct_result.cg_iterations);

    std::cout << "\nOutput written to " << outdir << "/" << std::endl;
    return 0;
}
