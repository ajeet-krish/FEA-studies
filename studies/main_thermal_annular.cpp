#include "fea.hpp"
#include "thermal.hpp"
#include <iostream>
#include <filesystem>
#include <cmath>

// ==========================================================================
// ANNULAR CYLINDER THERMAL -- Quarter-symmetry, inner/outer temperatures
// T_inner=500K at r=a, T_outer=300K at r=b
// Analytical: T(r) = (T_inner * ln(b/r) + T_outer * ln(r/a)) / ln(b/a)
// Domain: a=1.0m, b=2.0m, quarter-symmetry [0, b] x [0, b]
// Mesh: 32x32, cut out inner circle (r < a)
// ==========================================================================

int main(int argc, char* argv[]) {
    int nx = 48, ny = 48;
    if (argc > 1) nx = std::atoi(argv[1]);
    ny = nx;

    g_nx = nx;
    g_ny = ny;
    g_case = CaseType::THERMAL_ANNULAR;

    std::cout << "=== FEA-2D: Annular Cylinder Thermal ===" << std::endl;
    std::cout << "Mesh: " << nx << "x" << ny << std::endl;

    double a = 1.0;
    double b = 2.0;
    double T_inner = 500.0;
    double T_outer = 300.0;
    double k = 45.0;
    double t = 0.01;

    // Generate structured quad mesh on [0, b] x [0, b]
    auto m = mesh::generate_structured_quad(b, b, nx, ny);
    m.mat = Material::steel();
    m.mat.k = k;
    m.mat.t = t;

    // Remove nodes inside inner circle (r < a)
    std::vector<bool> node_active(m.num_nodes(), true);
    for (int i = 0; i < m.num_nodes(); ++i) {
        double r = std::sqrt(m.nodes[i].x * m.nodes[i].x + m.nodes[i].y * m.nodes[i].y);
        if (r < a - 1e-10) {
            node_active[i] = false;
        }
    }

    // Filter elements (remove any element with inactive nodes)
    std::vector<std::array<int, 4>> active_quads;
    for (const auto& elem : m.quad_elements) {
        bool all_active = true;
        for (int n : elem) {
            if (!node_active[n]) { all_active = false; break; }
        }
        if (all_active) active_quads.push_back(elem);
    }
    m.quad_elements = active_quads;

    // Renumber nodes to remove gaps
    std::vector<int> node_map(m.num_nodes(), -1);
    std::vector<Node> new_nodes;
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (node_active[i]) {
            node_map[i] = static_cast<int>(new_nodes.size());
            new_nodes.push_back(m.nodes[i]);
        }
    }
    m.nodes = new_nodes;
    for (auto& elem : m.quad_elements) {
        for (int& n : elem) n = node_map[n];
    }

    std::cout << "Nodes: " << m.num_nodes() << ", Elements: " << m.num_quads() << std::endl;

    // Apply thermal boundary conditions
    std::vector<thermal::ThermalDirichletBC> dirichlet_bcs;
    std::vector<thermal::ThermalNeumannBC> neumann_bcs;
    std::vector<thermal::ThermalRobinBC> robin_bcs;
    std::vector<double> heat_gen;

    double dx = b / nx;
    double tol = dx * 0.5;

    for (int i = 0; i < m.num_nodes(); ++i) {
        double r = std::sqrt(m.nodes[i].x * m.nodes[i].x + m.nodes[i].y * m.nodes[i].y);

        // T=500K on inner boundary (r=a)
        if (std::abs(r - a) < tol) {
            dirichlet_bcs.push_back({i, T_inner});
        }
        // T=300K on outer boundary (r=b)
        if (std::abs(r - b) < tol) {
            dirichlet_bcs.push_back({i, T_outer});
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

    // Validate: compare FEA T at r=(a+b)/2 against analytical
    double r_mid = (a + b) / 2.0;
    double T_mid_analytical = (T_inner * std::log(b / r_mid) + T_outer * std::log(r_mid / a)) / std::log(b / a);
    double T_mid_fea = 0.0;
    int mid_count = 0;
    for (int i = 0; i < m.num_nodes(); ++i) {
        double r = std::sqrt(m.nodes[i].x * m.nodes[i].x + m.nodes[i].y * m.nodes[i].y);
        if (std::abs(r - r_mid) < dx) {
            T_mid_fea += result.temperature[i];
            ++mid_count;
        }
    }
    if (mid_count > 0) T_mid_fea /= mid_count;

    std::cout << "\n--- Analytical vs FEA ---" << std::endl;
    std::cout << "T at r=(a+b)/2: FEA = " << T_mid_fea
              << " K, Analytical = " << T_mid_analytical << " K" << std::endl;
    std::cout << "Absolute error: " << std::abs(T_mid_fea - T_mid_analytical) << " K" << std::endl;
    double rel_error = std::abs(T_mid_fea - T_mid_analytical) / (T_inner - T_outer) * 100.0;
    std::cout << "Relative error: " << rel_error << "%" << std::endl;

    if (rel_error < 1.0) {
        std::cout << "PASS: Error < 1%" << std::endl;
    } else {
        std::cout << "FAIL: Error >= 1%" << std::endl;
    }

    // Output
    std::string outdir = "output/thermal_annular/simulations";
    std::filesystem::create_directories(outdir);

    postprocess::write_mesh_json(outdir + "/mesh.json", m);
    postprocess::write_temperature_json(outdir + "/temperature.json",
                                        m.nodes, result.temperature);
    postprocess::write_heat_flux_json(outdir + "/heat_flux.json",
                                      result.heat_flux_x, result.heat_flux_y);
    postprocess::write_thermal_meta_json(outdir + "/meta.json",
                                         m.num_nodes(), m.num_quads(),
                                         k, T_outer, T_inner,
                                         result.solve_time_ms, result.cg_iterations);

    std::cout << "Output written to " << outdir << "/" << std::endl;
    return 0;
}
