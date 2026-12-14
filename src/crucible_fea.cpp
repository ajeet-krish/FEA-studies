#include "fea.hpp"
#include "vtk_export.hpp"
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <vector>

#ifdef CRUCIBLE_HAS_EIGEN
#include <Eigen/Sparse>
#include <Eigen/SparseCholesky>
#endif

// ==========================================================================
// CRUCIBLE_FEA COMPILED LIBRARY -- Eigen3 Sparse Direct & VTK Export
// ==========================================================================

bool has_eigen_backend() {
#ifdef CRUCIBLE_HAS_EIGEN
    return true;
#else
    return false;
#endif
}

std::vector<double> solve_eigen_ldlt(const CSRMatrix& K, const std::vector<double>& b) {
#ifdef CRUCIBLE_HAS_EIGEN
    int n = K.nrows;
    if (static_cast<int>(b.size()) != n) {
        throw std::runtime_error("solve_eigen_ldlt: dimension mismatch");
    }

    std::vector<Eigen::Triplet<double>> triplets;
    triplets.reserve(K.values.size());
    for (int i = 0; i < n; ++i) {
        for (int k = K.row_ptr[i]; k < K.row_ptr[i + 1]; ++k) {
            triplets.emplace_back(i, K.col_ind[k], K.values[k]);
        }
    }

    Eigen::SparseMatrix<double> A(n, n);
    A.setFromTriplets(triplets.begin(), triplets.end());
    A.makeCompressed();

    Eigen::SimplicialLDLT<Eigen::SparseMatrix<double>> solver;
    solver.compute(A);
    if (solver.info() != Eigen::Success) {
        throw std::runtime_error("solve_eigen_ldlt: factorization failed");
    }

    Eigen::VectorXd rhs(n);
    for (int i = 0; i < n; ++i) rhs[i] = b[i];

    Eigen::VectorXd sol = solver.solve(rhs);
    if (solver.info() != Eigen::Success) {
        throw std::runtime_error("solve_eigen_ldlt: back-substitution failed");
    }

    std::vector<double> x(n);
    for (int i = 0; i < n; ++i) x[i] = sol[i];
    return x;
#else
    (void)K;
    (void)b;
    throw std::runtime_error("Eigen3 backend not enabled (rebuild with CRUCIBLE_ENABLE_EIGEN=ON)");
#endif
}

namespace vtk_export {

void write_vtu(
    const std::string& filepath,
    const Mesh& m,
    const std::vector<double>& u,
    const std::vector<postprocess::ElementStress>& stresses,
    const std::vector<double>& temperature) {

    std::ofstream f(filepath);
    if (!f.is_open()) {
        throw std::runtime_error("Cannot open VTU file for writing: " + filepath);
    }

    const int n_pts = m.num_nodes();
    const int n_cells = m.num_quads() + m.num_quad8s() + m.num_tris() +
                        m.num_bars() + m.num_hexes() + m.num_tets();
    const int dim = m.effective_dim();

    f << "<?xml version=\"1.0\"?>\n";
    f << "<VTKFile type=\"UnstructuredGrid\" version=\"0.1\" byte_order=\"LittleEndian\">\n";
    f << "  <UnstructuredGrid>\n";
    f << "    <Piece NumberOfPoints=\"" << n_pts << "\" NumberOfCells=\"" << n_cells << "\">\n";

    // PointData
    bool has_disp = (static_cast<int>(u.size()) == n_pts * dim);
    bool has_temp = (static_cast<int>(temperature.size()) == n_pts);
    if (has_disp || has_temp) {
        f << "      <PointData"
          << (has_disp ? " Vectors=\"Displacement\"" : "")
          << (has_temp ? " Scalars=\"Temperature\"" : "")
          << ">\n";
        if (has_disp) {
            f << "        <DataArray type=\"Float64\" Name=\"Displacement\" NumberOfComponents=\"3\" format=\"ascii\">\n";
            f << std::scientific << std::setprecision(8);
            for (int i = 0; i < n_pts; ++i) {
                double ux = u[m.dof_index(i, 0)];
                double uy = u[m.dof_index(i, 1)];
                double uz = (dim == 3) ? u[m.dof_index(i, 2)] : 0.0;
                f << "          " << ux << " " << uy << " " << uz << "\n";
            }
            f << "        </DataArray>\n";
        }
        if (has_temp) {
            f << "        <DataArray type=\"Float64\" Name=\"Temperature\" format=\"ascii\">\n";
            f << std::fixed << std::setprecision(6);
            for (int i = 0; i < n_pts; ++i) {
                f << "          " << temperature[i] << "\n";
            }
            f << "        </DataArray>\n";
        }
        f << "      </PointData>\n";
    }

    // CellData
    if (static_cast<int>(stresses.size()) == n_cells && n_cells > 0) {
        f << "      <CellData Scalars=\"VonMises\">\n";
        auto write_scalar = [&](const char* name, auto getter) {
            f << "        <DataArray type=\"Float64\" Name=\"" << name << "\" format=\"ascii\">\n";
            f << std::scientific << std::setprecision(6);
            for (int e = 0; e < n_cells; ++e) {
                f << "          " << getter(stresses[e]) << "\n";
            }
            f << "        </DataArray>\n";
        };
        write_scalar("VonMises", [](const postprocess::ElementStress& s) { return s.von_mises; });
        write_scalar("SigmaXX", [](const postprocess::ElementStress& s) { return s.sigma_xx; });
        write_scalar("SigmaYY", [](const postprocess::ElementStress& s) { return s.sigma_yy; });
        write_scalar("SigmaZZ", [](const postprocess::ElementStress& s) { return s.sigma_zz; });
        write_scalar("SigmaXY", [](const postprocess::ElementStress& s) { return s.sigma_xy; });
        f << "      </CellData>\n";
    }

    // Points
    f << "      <Points>\n";
    f << "        <DataArray type=\"Float64\" NumberOfComponents=\"3\" format=\"ascii\">\n";
    f << std::fixed << std::setprecision(8);
    for (int i = 0; i < n_pts; ++i) {
        f << "          " << m.nodes[i].x << " " << m.nodes[i].y << " " << m.nodes[i].z << "\n";
    }
    f << "        </DataArray>\n";
    f << "      </Points>\n";

    // Cells
    f << "      <Cells>\n";
    f << "        <DataArray type=\"Int32\" Name=\"connectivity\" format=\"ascii\">\n";
    std::vector<int> offsets;
    std::vector<int> types;
    offsets.reserve(n_cells);
    types.reserve(n_cells);
    int off = 0;

    for (const auto& e : m.quad_elements) {
        f << "          " << e[0] << " " << e[1] << " " << e[2] << " " << e[3] << "\n";
        off += 4; offsets.push_back(off); types.push_back(9);   // VTK_QUAD
    }
    for (const auto& e : m.quad8_elements) {
        f << "          " << e[0] << " " << e[1] << " " << e[2] << " " << e[3]
          << " " << e[4] << " " << e[5] << " " << e[6] << " " << e[7] << "\n";
        off += 8; offsets.push_back(off); types.push_back(23);  // VTK_QUADRATIC_QUAD
    }
    for (const auto& e : m.tri_elements) {
        f << "          " << e[0] << " " << e[1] << " " << e[2] << "\n";
        off += 3; offsets.push_back(off); types.push_back(5);   // VTK_TRIANGLE
    }
    for (const auto& e : m.bar_elements) {
        f << "          " << e[0] << " " << e[1] << "\n";
        off += 2; offsets.push_back(off); types.push_back(3);   // VTK_LINE
    }
    for (const auto& e : m.hex_elements) {
        f << "          " << e[0] << " " << e[1] << " " << e[2] << " " << e[3]
          << " " << e[4] << " " << e[5] << " " << e[6] << " " << e[7] << "\n";
        off += 8; offsets.push_back(off); types.push_back(12);  // VTK_HEXAHEDRON
    }
    for (const auto& e : m.tet_elements) {
        f << "          " << e[0] << " " << e[1] << " " << e[2] << " " << e[3] << "\n";
        off += 4; offsets.push_back(off); types.push_back(10);  // VTK_TETRA
    }
    f << "        </DataArray>\n";

    f << "        <DataArray type=\"Int32\" Name=\"offsets\" format=\"ascii\">\n          ";
    for (int v : offsets) f << v << " ";
    f << "\n        </DataArray>\n";

    f << "        <DataArray type=\"UInt8\" Name=\"types\" format=\"ascii\">\n          ";
    for (int t : types) f << t << " ";
    f << "\n        </DataArray>\n";

    f << "      </Cells>\n";
    f << "    </Piece>\n";
    f << "  </UnstructuredGrid>\n";
    f << "</VTKFile>\n";
}

}  // namespace vtk_export
