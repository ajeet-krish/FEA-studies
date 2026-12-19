#include "fea.hpp"
#include "thermal.hpp"
#include <iostream>
#include <filesystem>
#include <cmath>

// ==========================================================================
// MULTI-MATERIAL PLATE -- Two-material plate with different k values
// Left half: k1=45 W/mK (steel), Right half: k2=237 W/mK (aluminum)
// T_hot=500K on left edge, T_cold=300K on right edge
// Analytical at interface (x=L/2):
//   T_interface = (T_hot*k1/L1 + T_cold*k2/L2) / (k1/L1 + k2/L2)
//   For L1=L2=L: T_interface = (500*45 + 300*237) / (45+237) = 333.7K
// Domain: L=0.5m each half, total=1.0m, H=0.1m
// Mesh: 32x4 (16 elements in each material)
// ==========================================================================

// Custom thermal assembly with per-element conductivity
inline COOMatrix assemble_thermal_per_element(
    const std::vector<Node>& nodes,
    const std::vector<std::array<int, 4>>& quad_elements,
    const std::vector<double>& elem_k,
    double thickness) {

    int ndof = static_cast<int>(nodes.size());
    COOMatrix K(ndof, ndof);

    #pragma omp parallel
    {
        COOMatrix K_local(ndof, ndof);

        #pragma omp for nowait
        for (int e = 0; e < static_cast<int>(quad_elements.size()); ++e) {
            const auto& elem = quad_elements[e];
            std::array<Node, 4> elem_nodes;
            for (int i = 0; i < 4; ++i) {
                elem_nodes[i] = nodes[elem[i]];
            }

            auto Ke = thermal::Q4ThermalElement::conductivity(elem_nodes, elem_k[e], thickness);
            auto dof_idx = thermal::Q4ThermalElement::dof_indices(elem);

            for (int i = 0; i < 4; ++i) {
                for (int j = 0; j < 4; ++j) {
                    K_local.add(dof_idx[i], dof_idx[j], Ke[i][j]);
                }
            }
        }

        #pragma omp critical
        {
            for (size_t i = 0; i < K_local.val.size(); ++i) {
                K.add(K_local.row[i], K_local.col[i], K_local.val[i]);
            }
        }
    }

    return K;
}

int main(int argc, char* argv[]) {
    int nx = 32, ny = 4;
    if (argc > 1) nx = std::atoi(argv[1]);
    ny = std::max(2, nx / 8);

    g_nx = nx;
    g_ny = ny;
    g_case = CaseType::THERMAL_COMPOSITE;

    std::cout << "=== FEA-2D: Multi-Material Plate ===" << std::endl;
    std::cout << "Mesh: " << nx << "x" << ny << std::endl;

    double L_total = 1.0;
    double H = 0.1;
    double L_half = L_total / 2.0;
    double k1 = 45.0;     // steel
    double k2 = 237.0;    // aluminum
    double T_hot = 500.0;
    double T_cold = 300.0;
    double t = 0.01;

    // Generate structured quad mesh
    auto m = mesh::generate_structured_quad(L_total, H, nx, ny);
    m.mat = Material::steel();
    m.mat.k = k1;
    m.mat.t = t;

    // Assign per-element conductivity based on element centroid x-coordinate
    std::vector<double> elem_k(m.num_quads());
    for (int e = 0; e < m.num_quads(); ++e) {
        const auto& elem = m.quad_elements[e];
        double xc = 0.0;
        for (int i = 0; i < 4; ++i) {
            xc += m.nodes[elem[i]].x;
        }
        xc /= 4.0;
        elem_k[e] = (xc < L_half) ? k1 : k2;
    }

    // Apply thermal boundary conditions
    std::vector<thermal::ThermalDirichletBC> dirichlet_bcs;
    std::vector<thermal::ThermalNeumannBC> neumann_bcs;
    std::vector<thermal::ThermalRobinBC> robin_bcs;
    std::vector<double> heat_gen;

    double tol = 1e-10;
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x) < tol) {
            dirichlet_bcs.push_back({i, T_hot});
        }
        if (std::abs(m.nodes[i].x - L_total) < tol) {
            dirichlet_bcs.push_back({i, T_cold});
        }
    }

    std::cout << "Dirichlet BCs: " << dirichlet_bcs.size() << std::endl;

    // Custom assembly with per-element k
    int ndof = m.num_nodes();
    auto K_coo = assemble_thermal_per_element(m.nodes, m.quad_elements, elem_k, t);

    // Build RHS
    std::vector<double> f(ndof, 0.0);

    // Apply Robin BCs (none in this case, but interface for completeness)
    for (const auto& bc : robin_bcs) {
        f[bc.node] += bc.h * bc.T_inf;
        K_coo.add(bc.node, bc.node, bc.h);
    }

    // Apply Dirichlet BCs (penalty method with adaptive penalty)
    double penalty = thermal::compute_thermal_penalty(K_coo);
    for (const auto& bc : dirichlet_bcs) {
        K_coo.add(bc.node, bc.node, penalty);
        f[bc.node] += penalty * bc.value;
    }

    // Convert to CSR and solve
    auto K_csr = K_coo.to_csr();
    CGSolver cg(100000, 1.0e-10);
    auto cg_result = cg.solve(K_csr, f);

    std::vector<double> T = cg_result.x;

    std::cout << "CG iterations: " << cg_result.iterations << std::endl;
    std::cout << "Converged: " << (cg_result.converged ? "yes" : "no") << std::endl;

    // Compute heat fluxes using k1 for left half and k2 for right half
    int num_elem = m.num_quads();
    std::vector<double> hfx(num_elem, 0.0), hfy(num_elem, 0.0);
    for (int e = 0; e < num_elem; ++e) {
        const auto& elem = m.quad_elements[e];
        std::array<Node, 4> elem_nodes;
        std::array<double, 4> T_elem;
        for (int i = 0; i < 4; ++i) {
            elem_nodes[i] = m.nodes[elem[i]];
            T_elem[i] = T[elem[i]];
        }
        auto [qx, qy] = thermal::Q4ThermalElement::heat_flux(elem_nodes, T_elem, elem_k[e]);
        hfx[e] = qx;
        hfy[e] = qy;
    }

    // Validate: compare FEA T at interface against analytical T_interface
    double T_interface_analytical = (T_hot * k1 / L_half + T_cold * k2 / L_half) /
                                    (k1 / L_half + k2 / L_half);
    double T_interface_fea = 0.0;
    int iface_count = 0;
    double dx = L_total / nx;
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x - L_half) < dx) {
            T_interface_fea += T[i];
            ++iface_count;
        }
    }
    if (iface_count > 0) T_interface_fea /= iface_count;

    std::cout << "\n--- Analytical vs FEA ---" << std::endl;
    std::cout << "T at interface: FEA = " << T_interface_fea
              << " K, Analytical = " << T_interface_analytical << " K" << std::endl;
    std::cout << "Absolute error: " << std::abs(T_interface_fea - T_interface_analytical) << " K" << std::endl;
    double rel_error = std::abs(T_interface_fea - T_interface_analytical) / (T_hot - T_cold) * 100.0;
    std::cout << "Relative error: " << rel_error << "%" << std::endl;

    if (rel_error < 2.0) {
        std::cout << "PASS: Error < 2%" << std::endl;
    } else {
        std::cout << "FAIL: Error >= 2%" << std::endl;
    }

    // Output
    std::string outdir = "output/thermal_composite/simulations";
    std::filesystem::create_directories(outdir);

    postprocess::write_mesh_json(outdir + "/mesh.json", m);
    postprocess::write_temperature_json(outdir + "/temperature.json", m.nodes, T);
    postprocess::write_heat_flux_json(outdir + "/heat_flux.json", hfx, hfy);
    postprocess::write_thermal_meta_json(outdir + "/meta.json",
                                         m.num_nodes(), m.num_quads(),
                                         k1, T_cold, T_hot, 0.0, cg_result.iterations);

    std::cout << "Output written to " << outdir << "/" << std::endl;
    return 0;
}
