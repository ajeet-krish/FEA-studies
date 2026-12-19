#include "fea.hpp"
#include "thermal.hpp"
#include <iostream>
#include <filesystem>
#include <cmath>

// ==========================================================================
// 1D HEAT CONDUCTION -- Rectangular domain with prescribed temperatures
// T_hot=500K on left edge (x=0), T_cold=300K on right edge (x=L)
// Insulated top and bottom (natural BC)
// Analytical: T(x) = T_hot + (T_cold - T_hot) * x/L = 500 - 200*x/L
// Domain: L=1.0m, H=0.1m (thin strip to approximate 1D flow)
// Mesh: 32x4 (high aspect ratio)
// ==========================================================================

int main(int argc, char* argv[]) {
    int nx = 32, ny = 4;
    if (argc > 1) nx = std::atoi(argv[1]);
    ny = std::max(2, nx / 8);

    g_nx = nx;
    g_ny = ny;
    g_case = CaseType::THERMAL_1D;

    std::cout << "=== FEA-2D: 1D Heat Conduction ===" << std::endl;
    std::cout << "Mesh: " << nx << "x" << ny << std::endl;

    double L = 1.0;
    double H = 0.1;
    double T_hot = 500.0;
    double T_cold = 300.0;
    double k = 45.0;
    double t = 0.01;

    // Generate structured quad mesh
    auto m = mesh::generate_structured_quad(L, H, nx, ny);
    m.mat = Material::steel();
    m.mat.k = k;
    m.mat.t = t;

    // Apply Dirichlet BCs
    std::vector<thermal::ThermalDirichletBC> dirichlet_bcs;
    std::vector<thermal::ThermalNeumannBC> neumann_bcs;
    std::vector<thermal::ThermalRobinBC> robin_bcs;
    std::vector<double> heat_gen;

    double tol = 1e-10;
    for (int i = 0; i < m.num_nodes(); ++i) {
        // T=500K on left edge (x=0)
        if (std::abs(m.nodes[i].x) < tol) {
            dirichlet_bcs.push_back({i, T_hot});
        }
        // T=300K on right edge (x=L)
        if (std::abs(m.nodes[i].x - L) < tol) {
            dirichlet_bcs.push_back({i, T_cold});
        }
    }

    std::cout << "Dirichlet BCs: " << dirichlet_bcs.size() << std::endl;

    // Solve thermal problem
    auto result = thermal::solve_thermal(
        m.nodes, m.quad_elements, m.mat, t,
        dirichlet_bcs, neumann_bcs, robin_bcs, heat_gen);

    if (!result.success) {
        std::cerr << "Thermal solve failed: " << result.error_message << std::endl;
        return 1;
    }

    std::cout << "CG iterations: " << result.cg_iterations << std::endl;
    std::cout << "Solve time: " << std::fixed << std::setprecision(1)
              << result.solve_time_ms << " ms" << std::endl;

    // Validate: compare FEA T at x=L/2 against analytical T=400K
    double T_mid_analytical = T_hot + (T_cold - T_hot) * 0.5;
    double T_mid_fea = 0.0;
    int mid_count = 0;
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x - L * 0.5) < L / (2.0 * nx)) {
            T_mid_fea += result.temperature[i];
            ++mid_count;
        }
    }
    if (mid_count > 0) T_mid_fea /= mid_count;

    std::cout << "\n--- Analytical vs FEA ---" << std::endl;
    std::cout << "T at x=L/2: FEA = " << T_mid_fea
              << " K, Analytical = " << T_mid_analytical << " K" << std::endl;
    std::cout << "Absolute error: " << std::abs(T_mid_fea - T_mid_analytical) << " K" << std::endl;
    double rel_error = std::abs(T_mid_fea - T_mid_analytical) / (T_hot - T_cold) * 100.0;
    std::cout << "Relative error: " << rel_error << "%" << std::endl;

    if (rel_error < 0.1) {
        std::cout << "PASS: Error < 0.1%" << std::endl;
    } else {
        std::cout << "FAIL: Error >= 0.1%" << std::endl;
    }

    // Output
    std::string outdir = "output/thermal_1d/simulations";
    std::filesystem::create_directories(outdir);

    postprocess::write_mesh_json(outdir + "/mesh.json", m);
    postprocess::write_temperature_json(outdir + "/temperature.json",
                                        m.nodes, result.temperature);
    postprocess::write_heat_flux_json(outdir + "/heat_flux.json",
                                      result.heat_flux_x, result.heat_flux_y);
    postprocess::write_thermal_meta_json(outdir + "/meta.json",
                                         m.num_nodes(), m.num_quads(),
                                         k, T_cold, T_hot,
                                         result.solve_time_ms, result.cg_iterations);

    std::cout << "Output written to " << outdir << "/" << std::endl;
    return 0;
}
