#pragma once
#include <vector>
#include <algorithm>
#include <stdexcept>
#include <cmath>

// ==========================================================================
// SPARSE MATRIX -- COO (assembly) and CSR (solve) formats
// ==========================================================================

// ------------------------------------------------------------------
// CSR format: fast SpMV for iterative solvers
// ------------------------------------------------------------------
struct CSRMatrix {
    std::vector<double> values;
    std::vector<int> col_ind;
    std::vector<int> row_ptr;
    int nrows = 0;

    CSRMatrix() = default;

    // Matrix-vector product: y = A * x (OpenMP parallel for large systems)
    // Writes into pre-sized y to avoid allocating inside iterative solvers.
    void multiply(const std::vector<double>& x, std::vector<double>& y) const {
        if (static_cast<int>(x.size()) != nrows)
            throw std::runtime_error("CSR: dimension mismatch in multiply");
        if (static_cast<int>(y.size()) != nrows) y.resize(nrows, 0.0);
        const double* xp = x.data();
        double* yp = y.data();
        const int* rp = row_ptr.data();
        const int* ci = col_ind.data();
        const double* vv = values.data();
        #pragma omp parallel for schedule(static) if(nrows >= 512)
        for (int i = 0; i < nrows; ++i) {
            double sum = 0.0;
            for (int k = rp[i]; k < rp[i + 1]; ++k) {
                sum += vv[k] * xp[ci[k]];
            }
            yp[i] = sum;
        }
    }

    // Convenience allocating product
    std::vector<double> operator*(const std::vector<double>& x) const {
        std::vector<double> y;
        multiply(x, y);
        return y;
    }

    // Diagonal element
    double diagonal(int i) const {
        for (int k = row_ptr[i]; k < row_ptr[i + 1]; ++k) {
            if (col_ind[k] == i) return values[k];
        }
        return 0.0;
    }

    // Extract diagonal as vector
    std::vector<double> diagonal() const {
        std::vector<double> d(nrows, 0.0);
        for (int i = 0; i < nrows; ++i) {
            d[i] = diagonal(i);
        }
        return d;
    }
};

// ------------------------------------------------------------------
// COO format: natural for element assembly (append-only)
// ------------------------------------------------------------------
struct COOMatrix {
    std::vector<int> row;
    std::vector<int> col;
    std::vector<double> val;
    int nrows = 0;
    int ncols = 0;

    COOMatrix() = default;
    COOMatrix(int n) : nrows(n), ncols(n) {}
    COOMatrix(int nr, int nc) : nrows(nr), ncols(nc) {}

    // Append an entry (allows duplicates, sorted later)
    void add(int r, int c, double v) {
        row.push_back(r);
        col.push_back(c);
        val.push_back(v);
    }

    // Convert to CSR by sorting and compressing duplicates.
    // One sorted entry buffer and one merge pass; no whole-matrix copies.
    CSRMatrix to_csr() const {
        struct Entry {
            int row;
            int col;
            double val;
        };
        const int nnz = static_cast<int>(val.size());
        std::vector<Entry> entries;
        entries.reserve(nnz);
        for (int k = 0; k < nnz; ++k) {
            entries.push_back({row[k], col[k], val[k]});
        }

        std::sort(entries.begin(), entries.end(),
                  [](const Entry& a, const Entry& b) {
                      if (a.row != b.row) return a.row < b.row;
                      return a.col < b.col;
                  });

        CSRMatrix csr;
        csr.nrows = nrows;
        csr.values.reserve(nnz);
        csr.col_ind.reserve(nnz);
        csr.row_ptr.assign(nrows + 1, 0);

        int cur_row = -1;
        int prev_c = -1;
        for (const Entry& e : entries) {
            if (e.row != cur_row) {
                for (int rr = cur_row + 1; rr <= e.row; ++rr) {
                    csr.row_ptr[rr] = static_cast<int>(csr.values.size());
                }
                cur_row = e.row;
                prev_c = -1;
            }
            if (e.col == prev_c) {
                csr.values.back() += e.val;
            } else {
                csr.values.push_back(e.val);
                csr.col_ind.push_back(e.col);
                prev_c = e.col;
            }
        }
        for (int rr = cur_row + 1; rr <= nrows; ++rr) {
            csr.row_ptr[rr] = static_cast<int>(csr.values.size());
        }
        return csr;
    }
};

// ------------------------------------------------------------------
// Dense matrix utilities (for Cholesky)
// ------------------------------------------------------------------
struct DenseMatrix {
    int n = 0;
    std::vector<double> data;  // row-major: data[i*n + j]

    DenseMatrix() = default;
    explicit DenseMatrix(int size) : n(size), data(size * size, 0.0) {}

    double& at(int i, int j) { return data[i * n + j]; }
    double at(int i, int j) const { return data[i * n + j]; }

    // Convert sparse CSR to dense
    static DenseMatrix from_csr(const CSRMatrix& csr) {
        DenseMatrix D(csr.nrows);
        for (int i = 0; i < csr.nrows; ++i) {
            for (int k = csr.row_ptr[i]; k < csr.row_ptr[i + 1]; ++k) {
                D.at(i, csr.col_ind[k]) = csr.values[k];
            }
        }
        return D;
    }
};
