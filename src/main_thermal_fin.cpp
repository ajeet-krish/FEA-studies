#include "fea.hpp"
#include "thermal.hpp"
#include <iostream>
#include <filesystem>
#include <cmath>

// ==========================================================================
// CONVECTIVE COOLING FIN -- Rectangular fin with convection on top surface
// T_base=400K at x=0, convection on top (h=25 W/m2K, T_inf=300K)
// Insulated bottom and right
// Analytical (1D approx):
//   T(x) = T_inf + (T_base - T_inf) * cosh(m*(L-x)) / cosh(m*L)
//   m = sqrt(h*P/(k*A)) approx sqrt(2*h/(k*H)) for thin fins
// Domain: L=1.0m, H=0.05m (thin fin)
// Mesh: 32x4
// Material: Aluminum, k=237 W/mK
// ==========================================================================

int main(int argc, char* argv[]) {
    int nx = 32, ny = 4;
    if (argc > 1) nx = std::atoi(argv[1]);
    ny = std::max(2, nx / 8);

    g_nx = nx;
    g_ny = ny;
    g_case = CaseType::THERMAL_FIN;

    std::cout << "=== FEA-2D: Convective Cooling Fin ===" << std::endl;
    std::cout << "Mesh: " << nx << "x" << ny << std::endl;

    double L = 1.0;
    double H = 0.05;
    double T_base = 400.0;
    double T_inf = 300.0;
    double h_conv = 25.0;
    double k = 237.0;
    double t = 0.01;

    // 1D analytical parameter (convection on ONE side: top only)
    // For one-side convection: m = sqrt(h/(k*H))
    // For both-sides convection: m = sqrt(2*h/(k*H))
    // Our 2D model has convection on top only, so use one-side formula
    double m = std::sqrt(h_conv / (k * H));
    std::cout << "Fin parameter m = " << m << " 1/m (one-side convection)" << std::endl;

    // Generate structured quad mesh
    auto m_mesh = mesh::generate_structured_quad(L, H, nx, ny);
    m_mesh.mat = Material::aluminum();
    m_mesh.mat.k = k;
    m_mesh.mat.t = t;

    // Apply thermal boundary conditions
    std::vector<thermal::ThermalDirichletBC> dirichlet_bcs;
    std::vector<thermal::ThermalNeumannBC> neumann_bcs;
    std::vector<thermal::ThermalRobinBC> robin_bcs;
    std::vector<double> heat_gen;

    double tol = 1e-10;
    double dx = L / nx;

    for (int i = 0; i < m_mesh.num_nodes(); ++i) {
        // T=400K at x=0 (base)
        if (std::abs(m_mesh.nodes[i].x) < tol) {
            dirichlet_bcs.push_back({i, T_base});
        }
        // Convection on top surface (y=H)
        if (std::abs(m_mesh.nodes[i].y - H) < tol) {
            // Compute tributary length along x-axis: dx for interior, dx/2 for corners
            double trib = dx;
            if (std::abs(m_mesh.nodes[i].x) < tol ||
                std::abs(m_mesh.nodes[i].x - L) < tol) {
                trib = dx / 2.0;
            }
            robin_bcs.push_back({i, h_conv, T_inf, trib});
        }
    }

    std::cout << "Dirichlet BCs: " << dirichlet_bcs.size() << std::endl;
    std::cout << "Robin BCs (convection): " << robin_bcs.size() << std::endl;

    // Solve thermal problem
    auto result = thermal::solve_thermal(
        m_mesh.nodes, m_mesh.quad_elements, m_mesh.mat, t,
        dirichlet_bcs, neumann_bcs, robin_bcs, heat_gen);

    if (!result.success) {
        std::cerr << "Thermal solve failed: " << result.error_message << std::endl;
        return 1;
    }

    std::cout << "CG iterations: " << result.cg_iterations << std::endl;
    std::cout << "Solve time: " << std::fixed << std::setprecision(1)
              << result.solve_time_ms << " ms" << std::endl;

    // Validate: compare FEA T at x=L/2 against 1D analytical
    double T_mid_analytical = T_inf + (T_base - T_inf) * std::cosh(m * (L - L / 2.0)) / std::cosh(m * L);
    double T_mid_fea = 0.0;
    int mid_count = 0;
    for (int i = 0; i < m_mesh.num_nodes(); ++i) {
        if (std::abs(m_mesh.nodes[i].x - L / 2.0) < dx) {
            T_mid_fea += result.temperature[i];
            ++mid_count;
        }
    }
    if (mid_count > 0) T_mid_fea /= mid_count;

    std::cout << "\n--- Analytical vs FEA ---" << std::endl;
    std::cout << "T at x=L/2: FEA = " << T_mid_fea
              << " K, Analytical = " << T_mid_analytical << " K" << std::endl;
    std::cout << "Absolute error: " << std::abs(T_mid_fea - T_mid_analytical) << " K" << std::endl;
    double rel_error = std::abs(T_mid_fea - T_mid_analytical) / (T_base - T_inf) * 100.0;
    std::cout << "Relative error: " << rel_error << "%" << std::endl;

    if (rel_error < 5.0) {
        std::cout << "PASS: Error < 5%" << std::endl;
    } else {
        std::cout << "FAIL: Error >= 5%" << std::endl;
    }

    // Output
    std::string outdir = "output/thermal_fin/simulations";
    std::filesystem::create_directories(outdir);

    postprocess::write_mesh_json(outdir + "/mesh.json", m_mesh);
    postprocess::write_temperature_json(outdir + "/temperature.json",
                                        m_mesh.nodes, result.temperature);
    postprocess::write_heat_flux_json(outdir + "/heat_flux.json",
                                      result.heat_flux_x, result.heat_flux_y);
    postprocess::write_thermal_meta_json(outdir + "/meta.json",
                                         m_mesh.num_nodes(), m_mesh.num_quads(),
                                         k, T_inf, T_base,
                                         result.solve_time_ms, result.cg_iterations);

    std::cout << "Output written to " << outdir << "/" << std::endl;
    return 0;
}
