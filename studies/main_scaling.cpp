#include "fea.hpp"
#include <iostream>
#include <fstream>
#include <filesystem>
#include <iomanip>
#include <vector>
#include <cmath>

// ==========================================================================
// SOLVER SCALING BENCHMARK -- Eigen SimplicialLDLT vs Preconditioned CG
// Benchmarks 3D H8 cantilever meshes from ~400 to ~15,000 DOFs
// ==========================================================================

int main() {
    std::cout << "=== CrucibleFEA: 3D Solver Scaling Benchmark ===" << std::endl;

    struct MeshSize { int nx, ny, nz; };
    std::vector<MeshSize> sizes = {
        {10, 3, 2},   // 396 DOFs
        {16, 4, 3},   // 1,020 DOFs
        {24, 6, 4},   // 2,625 DOFs
        {32, 8, 6},   // 6,930 DOFs
        {40, 10, 8}   // 14,553 DOFs
    };

    struct Row {
        int dofs = 0;
        size_t nnz = 0;
        double eigen_ms = 0.0;
        double jacobi_ms = 0.0; int jacobi_it = 0;
        double block_ms = 0.0;  int block_it = 0;
    };

    std::vector<Row> rows;

    for (const auto& s : sizes) {
        Mesh m = mesh::generate_structured_hex(1.0, 0.25, 0.1, s.nx, s.ny, s.nz);
        m.dim = 3;
        m.mat = Material::steel();
        for (int i = 0; i < m.num_nodes(); ++i) {
            if (std::abs(m.nodes[i].x) < 1e-12) {
                m.dirichlet.push_back({i, 0, 0.0});
                m.dirichlet.push_back({i, 1, 0.0});
                m.dirichlet.push_back({i, 2, 0.0});
            }
            if (std::abs(m.nodes[i].x - 1.0) < 1e-12 && std::abs(m.nodes[i].y - 0.25) < 1e-12) {
                m.neumann.push_back({i, 1, -200.0});
            }
        }

        Row row;
        row.dofs = m.num_dofs();

        auto run_cfg = [&](LinearSolverType st, preconditioners::PreconditionerType pt,
                           double& ms_out, int& it_out) {
            fea::SolverConfig cfg;
            cfg.solver = st;
            cfg.prec = pt;
            cfg.bc_mode = BCEnforcement::ELIMINATION;
            cfg.cg_max_iter = 5000;
            cfg.cg_tol = 1e-10;
            cfg.verbose = false;
            auto r = fea::solve(m, cfg);
            ms_out = r.solve_time_ms;
            it_out = r.cg_iterations;
            row.nnz = r.K_csr.values.size();
        };

        int dummy_it = 0;
        if (has_eigen_backend()) {
            run_cfg(LinearSolverType::EIGEN_LDLT, preconditioners::PreconditionerType::JACOBI, row.eigen_ms, dummy_it);
        }
        run_cfg(LinearSolverType::CG, preconditioners::PreconditionerType::JACOBI, row.jacobi_ms, row.jacobi_it);
        run_cfg(LinearSolverType::CG, preconditioners::PreconditionerType::BLOCK_JACOBI, row.block_ms, row.block_it);

        std::cout << "DOFs=" << row.dofs << " (nnz=" << row.nnz << "): "
                  << "Eigen=" << std::fixed << std::setprecision(1) << row.eigen_ms << " ms | "
                  << "Jacobi=" << row.jacobi_ms << " ms (" << row.jacobi_it << " it) | "
                  << "BlockJacobi=" << row.block_ms << " ms (" << row.block_it << " it)" << std::endl;
        rows.push_back(row);
    }

    std::filesystem::create_directories("output/scaling");
    std::ofstream f("output/scaling/scaling.json");
    f << "[\n";
    for (size_t i = 0; i < rows.size(); ++i) {
        const auto& r = rows[i];
        f << "  {\"dofs\": " << r.dofs
          << ", \"nnz\": " << r.nnz
          << ", \"eigen_ms\": " << r.eigen_ms
          << ", \"jacobi_ms\": " << r.jacobi_ms << ", \"jacobi_it\": " << r.jacobi_it
          << ", \"block_ms\": " << r.block_ms << ", \"block_it\": " << r.block_it
          << "}" << (i + 1 < rows.size() ? "," : "") << "\n";
    }
    f << "]\n";
    std::cout << "Output written to output/scaling/scaling.json" << std::endl;
    return 0;
}
