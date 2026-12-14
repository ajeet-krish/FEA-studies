#include "fea.hpp"
#include "thermal.hpp"
#include <iostream>
#include <filesystem>
#include <cmath>

// ==========================================================================
// SQUARE PLATE WITH HEAT GENERATION -- Uniform volumetric heat source
// T=0 on all 4 edges, Q=1000 W/m3 on all elements
// Analytical (Fourier series): T_max at center approximately
//   T_max = 0.0737 * Q * L^2 / k for square plate
// Domain: L=1.0m
// Mesh: 32x32
// Material: Steel, k=45 W/mK
// ==========================================================================

int main(int argc, char* argv[]) {
    int nx = 32, ny = 32;
    if (argc > 1) nx = std::atoi(argv[1]);
    ny = nx;

    g_nx = nx;
    g_ny = ny;
    g_case = CaseType::THERMAL_HEAT_GEN;

    std::cout << "=== FEA-2D: Square Plate with Heat Generation ===" << std::endl;
    std::cout << "Mesh: " << nx << "x" << ny << std::endl;

    double L = 1.0;
    double Q = 1000.0;
    double k = 45.0;
    double t = 0.01;

    // Generate structured quad mesh
    auto m = mesh::generate_structured_quad(L, L, nx, ny);
    m.mat = Material::steel();
    m.mat.k = k;
    m.mat.t = t;

    // Apply Dirichlet BCs: T=0 on all 4 edges
    std::vector<thermal::ThermalDirichletBC> dirichlet_bcs;
    std::vector<thermal::ThermalNeumannBC> neumann_bcs;
    std::vector<thermal::ThermalRobinBC> robin_bcs;

    double tol = 1e-10;
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x) < tol ||
            std::abs(m.nodes[i].x - L) < tol ||
            std::abs(m.nodes[i].y) < tol ||
            std::abs(m.nodes[i].y - L) < tol) {
            dirichlet_bcs.push_back({i, 0.0});
        }
    }

    // Uniform heat generation on all elements
    std::vector<double> heat_gen(m.num_quads(), Q);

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

    // Analytical reference: T_max at center for square plate with uniform generation
    // From analytical tables: T_max = 0.0737 * Q * L^2 / k
    double T_max_analytical = 0.0737 * Q * L * L / k;

    // Find FEA max temperature
    double T_max_fea = 0.0;
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (result.temperature[i] > T_max_fea) {
            T_max_fea = result.temperature[i];
        }
    }

    std::cout << "\n--- Analytical vs FEA ---" << std::endl;
    std::cout << "T_max (center): FEA = " << T_max_fea
              << " K, Analytical = " << T_max_analytical << " K" << std::endl;
    std::cout << "Absolute error: " << std::abs(T_max_fea - T_max_analytical) << " K" << std::endl;
    double rel_error = std::abs(T_max_fea - T_max_analytical) / T_max_analytical * 100.0;
    std::cout << "Relative error: " << rel_error << "%" << std::endl;

    if (rel_error < 5.0) {
        std::cout << "PASS: Error < 5%" << std::endl;
    } else {
        std::cout << "FAIL: Error >= 5%" << std::endl;
    }

    // Output
    std::string outdir = "output/thermal_heat_gen/simulations";
    std::filesystem::create_directories(outdir);

    postprocess::write_mesh_json(outdir + "/mesh.json", m);
    postprocess::write_temperature_json(outdir + "/temperature.json",
                                        m.nodes, result.temperature);
    postprocess::write_heat_flux_json(outdir + "/heat_flux.json",
                                      result.heat_flux_x, result.heat_flux_y);
    postprocess::write_thermal_meta_json(outdir + "/meta.json",
                                         m.num_nodes(), m.num_quads(),
                                         k, 0.0, T_max_fea,
                                         result.solve_time_ms, result.cg_iterations);

    std::cout << "Output written to " << outdir << "/" << std::endl;
    return 0;
}
