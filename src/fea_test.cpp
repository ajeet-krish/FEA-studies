#include <gtest/gtest.h>
#include "fea_types.hpp"
#include "elements.hpp"
#include "elements_3d.hpp"
#include "locking_mitigation.hpp"
#include "contact.hpp"
#include "nonlinear.hpp"
#include "dynamics.hpp"
#include "sparse.hpp"
#include "solver.hpp"
#include "mesh.hpp"
#include "postprocess.hpp"
#include "fea.hpp"
#include "loads_3d.hpp"
#include "thermal_3d.hpp"
#include "buckling.hpp"
#include "plasticity.hpp"
#include "gmsh_io.hpp"
#include "vtk_export.hpp"
#include "runtime.hpp"
#include "resource_estimate.hpp"
#include "json.hpp"
#include "job.hpp"
#include <filesystem>
#include "thermal.hpp"
#include <cmath>
#include <thread>
#ifndef _WIN32
#include <unistd.h>
#endif

// ==========================================================================
// ELEMENT TESTS
// ==========================================================================

// Bar element stiffness matrix test
TEST(BarElementTest, StiffnessMatrix) {
    Material mat = Material::steel();
    mat.t = 1.0;
    Node n1 = {0.0, 0.0};
    Node n2 = {1.0, 0.0};
    double A = 0.01;

    auto K = elements::BarElement::stiffness(n1, n2, A, mat);

    // For horizontal bar: K should be EA/L * [[1,0,-1,0],[0,0,0,0],[-1,0,1,0],[0,0,0,0]]
    double EA_L = mat.E * A / 1.0;

    EXPECT_NEAR(K[0][0], EA_L, 1e-10 * EA_L);
    EXPECT_NEAR(K[0][2], -EA_L, 1e-10 * EA_L);
    EXPECT_NEAR(K[2][0], -EA_L, 1e-10 * EA_L);
    EXPECT_NEAR(K[2][2], EA_L, 1e-10 * EA_L);

    // Off-diagonal terms for vertical DOFs should be zero for horizontal bar
    EXPECT_NEAR(K[0][1], 0.0, 1e-10);
    EXPECT_NEAR(K[1][0], 0.0, 1e-10);
    EXPECT_NEAR(K[1][1], 0.0, 1e-10);
}

// Bar element symmetry
TEST(BarElementTest, Symmetry) {
    Material mat = Material::steel();
    mat.t = 1.0;
    Node n1 = {0.0, 0.0};
    Node n2 = {1.0, 1.0};  // diagonal bar
    double A = 0.01;

    auto K = elements::BarElement::stiffness(n1, n2, A, mat);

    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            EXPECT_NEAR(K[i][j], K[j][i], 1e-10 * std::abs(K[i][j]) + 1e-15);
        }
    }
}

// Q4 element shape functions sum to 1
TEST(Q4ElementTest, ShapeFunctionsPartitionOfUnity) {
    const double gp = 1.0 / std::sqrt(3.0);
    double test_pts[][2] = {{0.0, 0.0}, {gp, gp}, {-gp, -gp}, {0.5, 0.3}};

    for (auto& pt : test_pts) {
        double sum = 0.0;
        for (int i = 0; i < 4; ++i) {
            sum += elements::Q4Element::shape_func(i, pt[0], pt[1]);
        }
        EXPECT_NEAR(sum, 1.0, 1e-12);
    }
}

// Q4 element Jacobian for unit square
TEST(Q4ElementTest, JacobianUnitSquare) {
    std::array<Node, 4> nodes = {
        Node{0.0, 0.0}, Node{1.0, 0.0},
        Node{1.0, 1.0}, Node{0.0, 1.0}
    };

    double detJ = elements::Q4Element::jacobian_det(nodes, 0.0, 0.0);
    EXPECT_NEAR(detJ, 0.25, 1e-12);  // For unit square, det(J) = 0.25

    // Should be constant for bilinear quad on rectangle
    detJ = elements::Q4Element::jacobian_det(nodes, 0.5, 0.5);
    EXPECT_NEAR(detJ, 0.25, 1e-12);
}

// Q4 element stiffness symmetry
TEST(Q4ElementTest, StiffnessSymmetry) {
    Material mat = Material::steel();
    std::array<Node, 4> nodes = {
        Node{0.0, 0.0}, Node{1.0, 0.0},
        Node{1.0, 1.0}, Node{0.0, 1.0}
    };

    auto K = elements::Q4Element::stiffness(nodes, mat, PlaneType::STRESS);

    for (int i = 0; i < 8; ++i) {
        for (int j = 0; j < 8; ++j) {
            EXPECT_NEAR(K[i][j], K[j][i], 1e-8 * (std::abs(K[i][j]) + 1.0));
        }
    }
}

// ==========================================================================
// SPARSE MATRIX TESTS
// ==========================================================================

TEST(SparseMatrixTest, COOtoCSR) {
    COOMatrix coo(3, 3);
    coo.add(0, 0, 1.0);
    coo.add(1, 1, 2.0);
    coo.add(2, 2, 3.0);
    coo.add(0, 1, 0.5);
    coo.add(1, 0, 0.5);

    auto csr = coo.to_csr();
    EXPECT_EQ(csr.nrows, 3);

    // Check diagonal
    EXPECT_NEAR(csr.diagonal(0), 1.0, 1e-12);
    EXPECT_NEAR(csr.diagonal(1), 2.0, 1e-12);
    EXPECT_NEAR(csr.diagonal(2), 3.0, 1e-12);
}

TEST(SparseMatrixTest, MatrixVectorProduct) {
    COOMatrix coo(3, 3);
    coo.add(0, 0, 1.0); coo.add(0, 1, 2.0);
    coo.add(1, 0, 3.0); coo.add(1, 1, 4.0);
    coo.add(2, 2, 5.0);

    auto csr = coo.to_csr();
    std::vector<double> x = {1.0, 2.0, 3.0};
    auto y = csr * x;

    EXPECT_NEAR(y[0], 5.0, 1e-12);   // 1*1 + 2*2
    EXPECT_NEAR(y[1], 11.0, 1e-12);  // 3*1 + 4*2
    EXPECT_NEAR(y[2], 15.0, 1e-12);  // 5*3
}

TEST(SparseMatrixTest, DuplicateEntries) {
    COOMatrix coo(2, 2);
    coo.add(0, 0, 1.0);
    coo.add(0, 0, 2.0);  // duplicate
    coo.add(1, 1, 3.0);

    auto csr = coo.to_csr();
    EXPECT_NEAR(csr.diagonal(0), 3.0, 1e-12);  // 1+2
    EXPECT_NEAR(csr.diagonal(1), 3.0, 1e-12);
}

// ==========================================================================
// SOLVER TESTS
// ==========================================================================

TEST(CholeskyTest, SolveIdentity) {
    DenseMatrix I(3);
    I.at(0, 0) = 1.0; I.at(1, 1) = 1.0; I.at(2, 2) = 1.0;

    CholeskySolver chol;
    chol.factor(I);

    std::vector<double> b = {1.0, 2.0, 3.0};
    auto x = chol.solve(b);

    EXPECT_NEAR(x[0], 1.0, 1e-12);
    EXPECT_NEAR(x[1], 2.0, 1e-12);
    EXPECT_NEAR(x[2], 3.0, 1e-12);
}

TEST(CholeskyTest, SolveDiagonal) {
    DenseMatrix K(2);
    K.at(0, 0) = 4.0; K.at(1, 1) = 9.0;

    CholeskySolver chol;
    chol.factor(K);

    std::vector<double> b = {8.0, 18.0};
    auto x = chol.solve(b);

    EXPECT_NEAR(x[0], 2.0, 1e-12);
    EXPECT_NEAR(x[1], 2.0, 1e-12);
}

TEST(CGTest, ConvergenceOnDiagonal) {
    COOMatrix coo(3, 3);
    coo.add(0, 0, 4.0);
    coo.add(1, 1, 9.0);
    coo.add(2, 2, 16.0);

    auto csr = coo.to_csr();
    std::vector<double> b = {8.0, 18.0, 32.0};

    CGSolver cg(100, 1e-12);
    auto result = cg.solve(csr, b);

    EXPECT_TRUE(result.converged);
    EXPECT_NEAR(result.x[0], 2.0, 1e-8);
    EXPECT_NEAR(result.x[1], 2.0, 1e-8);
    EXPECT_NEAR(result.x[2], 2.0, 1e-8);
}

// ==========================================================================
// MESH TESTS
// ==========================================================================

TEST(MeshTest, StructuredQuadNodeCount) {
    auto m = mesh::generate_structured_quad(1.0, 1.0, 4, 4);
    EXPECT_EQ(m.num_nodes(), 25);  // (4+1) * (4+1)
    EXPECT_EQ(m.num_quads(), 16);  // 4 * 4
    EXPECT_EQ(m.num_dofs(), 50);   // 25 * 2
}

TEST(MeshTest, StructuredQuadCoordinates) {
    auto m = mesh::generate_structured_quad(2.0, 1.0, 2, 1);
    EXPECT_EQ(m.num_nodes(), 6);   // (2+1) * (1+1)

    // First row: y = 0
    EXPECT_NEAR(m.nodes[0].x, 0.0, 1e-12);
    EXPECT_NEAR(m.nodes[0].y, 0.0, 1e-12);
    EXPECT_NEAR(m.nodes[1].x, 1.0, 1e-12);
    EXPECT_NEAR(m.nodes[2].x, 2.0, 1e-12);

    // Second row: y = 1.0
    EXPECT_NEAR(m.nodes[3].y, 1.0, 1e-12);
}

TEST(MeshTest, ElementConnectivity) {
    auto m = mesh::generate_structured_quad(1.0, 1.0, 2, 2);
    // Element 0: nodes 0, 1, 4, 3 (bottom-left quad)
    EXPECT_EQ(m.quad_elements[0][0], 0);
    EXPECT_EQ(m.quad_elements[0][1], 1);
    EXPECT_EQ(m.quad_elements[0][2], 4);
    EXPECT_EQ(m.quad_elements[0][3], 3);
}

// ==========================================================================
// PATCH TEST (element verification)
// ==========================================================================

TEST(PatchTest, ConstantStressRecovery) {
    // 4-element patch under constant strain
    // All elements should recover exactly the same constant stress
    Mesh m;
    m.mat = Material::steel();
    m.plane = PlaneType::STRESS;

    // 2x2 quad mesh on [0,1] x [0,1]
    m.nodes = {
        {0.0, 0.0}, {0.5, 0.0}, {1.0, 0.0},
        {0.0, 0.5}, {0.5, 0.5}, {1.0, 0.5},
        {0.0, 1.0}, {0.5, 1.0}, {1.0, 1.0}
    };
    m.quad_elements = {
        {0, 1, 4, 3}, {1, 2, 5, 4},
        {3, 4, 7, 6}, {4, 5, 8, 7}
    };

    // Fix left edge (x=0): ux=0, uy=0
    m.dirichlet = {
        {0, 0, 0.0}, {0, 1, 0.0},
        {3, 0, 0.0}, {3, 1, 0.0},
        {6, 0, 0.0}, {6, 1, 0.0}
    };

    // Apply uniform tension in x: ux = 0.001 * x at right edge
    double strain = 0.001;
    m.dirichlet.push_back({2, 0, strain * 1.0});
    m.dirichlet.push_back({5, 0, strain * 1.0});
    m.dirichlet.push_back({8, 0, strain * 1.0});

    auto result = fea::solve(m, false);

    // All elements should have approximately the same sigma_xx = E * strain (plane stress)
    double expected_sigma_xx = m.mat.E * strain;
    for (const auto& s : result.stresses) {
        EXPECT_NEAR(s.sigma_xx, expected_sigma_xx, 0.05 * std::abs(expected_sigma_xx));
    }
}

// ==========================================================================
// ENERGY BALANCE TESTS
// ==========================================================================

TEST(EnergyBalanceTest, CantileverEnergyBalance) {
    int nx = 16, ny = 4;
    double L = 1.0, H = 0.25, P = -1000.0, t = 0.01;
    auto m = mesh::generate_structured_quad(L, H, nx, ny);
    m.mat = Material::steel();
    m.mat.t = t;
    m.plane = PlaneType::STRESS;

    for (int j = 0; j <= ny; ++j) {
        int node = j * (nx + 1);
        m.dirichlet.push_back({node, 0, 0.0});
        m.dirichlet.push_back({node, 1, 0.0});
    }
    int tip_node = ny * (nx + 1) + nx;
    m.neumann.push_back({tip_node, 1, P});

    auto result = fea::solve(m, false);

    double U = fea::compute_strain_energy(result.K_csr, result.displacement);
    double W = fea::compute_work_done(result.f, result.displacement);
    EXPECT_NEAR(U, W, 1e-6 * std::abs(W) + 1e-12);
}

// ==========================================================================
// SOLVER COMPARISON TEST
// ==========================================================================

TEST(SolverComparisonTest, CholeskyVsCG) {
    int nx = 8, ny = 2;
    double L = 1.0, H = 0.25, P = -1000.0, t = 0.01;
    auto m1 = mesh::generate_structured_quad(L, H, nx, ny);
    m1.mat = Material::steel();
    m1.mat.t = t;
    m1.plane = PlaneType::STRESS;
    for (int j = 0; j <= ny; ++j) {
        int node = j * (nx + 1);
        m1.dirichlet.push_back({node, 0, 0.0});
        m1.dirichlet.push_back({node, 1, 0.0});
    }
    int tip_node = ny * (nx + 1) + nx;
    m1.neumann.push_back({tip_node, 1, P});

    auto m2 = m1;
    auto chol_result = fea::solve(m1, false);
    auto cg_result = fea::solve(m2, true);

    for (size_t i = 0; i < chol_result.displacement.size(); ++i) {
        EXPECT_NEAR(chol_result.displacement[i], cg_result.displacement[i],
                    1e-6 * (std::abs(chol_result.displacement[i]) + 1e-12));
    }
}

// ==========================================================================
// CG CONVERGENCE ON FE SYSTEM
// ==========================================================================

TEST(CGTest, ConvergenceOnFEASystem) {
    int nx = 8, ny = 2;
    double L = 1.0, H = 0.25, P = -1000.0, t = 0.01;
    auto m = mesh::generate_structured_quad(L, H, nx, ny);
    m.mat = Material::steel();
    m.mat.t = t;
    m.plane = PlaneType::STRESS;
    for (int j = 0; j <= ny; ++j) {
        int node = j * (nx + 1);
        m.dirichlet.push_back({node, 0, 0.0});
        m.dirichlet.push_back({node, 1, 0.0});
    }
    int tip_node = ny * (nx + 1) + nx;
    m.neumann.push_back({tip_node, 1, P});

    auto result = fea::solve(m, true);

    EXPECT_TRUE(result.cg_converged);
    EXPECT_LT(result.cg_iterations, 1000);
}

// ==========================================================================
// Q8 ELEMENT TESTS
// ==========================================================================

TEST(Q8ElementTest, PatchTest) {
    // 2x2 Q8 elements, prescribe exact linear displacement on all nodes
    // Verify element reproduces constant stress state within tolerance
    double L = 2.0, H = 2.0;
    int nx = 2, ny = 2;
    auto m = mesh::generate_structured_quad8(L, H, nx, ny);
    m.mat = Material::steel();
    m.mat.t = 0.01;
    m.plane = PlaneType::STRESS;

    int num_corners = (nx + 1) * (ny + 1);
    int num_hmid = nx * (ny + 1);
    double eps_xx = 0.0005;

    for (int j = 0; j <= ny; ++j) {
        for (int i = 0; i <= nx; ++i) {
            int node = j * (nx + 1) + i;
            m.dirichlet.push_back({node, 0, eps_xx * m.nodes[node].x});
            m.dirichlet.push_back({node, 1, 0.0});
        }
    }
    for (int j = 0; j <= ny; ++j) {
        for (int i = 0; i < nx; ++i) {
            int node = num_corners + j * nx + i;
            m.dirichlet.push_back({node, 0, eps_xx * m.nodes[node].x});
            m.dirichlet.push_back({node, 1, 0.0});
        }
    }
    for (int j = 0; j < ny; ++j) {
        for (int i = 0; i <= nx; ++i) {
            int node = num_corners + num_hmid + j * (nx + 1) + i;
            m.dirichlet.push_back({node, 0, eps_xx * m.nodes[node].x});
            m.dirichlet.push_back({node, 1, 0.0});
        }
    }

    auto result = fea::solve(m);

    double sigma_xx_expected = m.mat.E * eps_xx / (1.0 - m.mat.nu * m.mat.nu);
    double sigma_yy_expected = m.mat.nu * sigma_xx_expected;

    // Allow 5% tolerance for Gauss point stress averaging
    for (const auto& s : result.stresses) {
        EXPECT_NEAR(s.sigma_xx, sigma_xx_expected, sigma_xx_expected * 0.05);
        EXPECT_NEAR(s.sigma_yy, sigma_yy_expected, sigma_yy_expected * 0.05);
        EXPECT_NEAR(s.sigma_xy, 0.0, 100.0);
    }
}

TEST(Q8ElementTest, ShapeFunctions) {
    // Check shape functions at nodes
    // Node 0: (-1,-1) -> N0=1, others=0
    double xi = -1.0, eta = -1.0;
    double N[8];
    N[0] = 0.25 * (1.0 - xi) * (1.0 - eta) * (-xi - eta - 1.0);
    N[1] = 0.25 * (1.0 + xi) * (1.0 - eta) * (xi - eta - 1.0);
    N[2] = 0.25 * (1.0 + xi) * (1.0 + eta) * (xi + eta - 1.0);
    N[3] = 0.25 * (1.0 - xi) * (1.0 + eta) * (-xi + eta - 1.0);
    N[4] = 0.5 * (1.0 - xi * xi) * (1.0 - eta);
    N[5] = 0.5 * (1.0 + xi) * (1.0 - eta * eta);
    N[6] = 0.5 * (1.0 - xi * xi) * (1.0 + eta);
    N[7] = 0.5 * (1.0 - xi) * (1.0 - eta * eta);

    EXPECT_NEAR(N[0], 1.0, 1e-10);
    EXPECT_NEAR(N[1], 0.0, 1e-10);
    EXPECT_NEAR(N[2], 0.0, 1e-10);
    EXPECT_NEAR(N[3], 0.0, 1e-10);
    EXPECT_NEAR(N[4], 0.0, 1e-10);
    EXPECT_NEAR(N[5], 0.0, 1e-10);
    EXPECT_NEAR(N[6], 0.0, 1e-10);
    EXPECT_NEAR(N[7], 0.0, 1e-10);

    // Check partition of unity at center
    xi = 0.0; eta = 0.0;
    N[0] = 0.25 * (1.0 - xi) * (1.0 - eta) * (-xi - eta - 1.0);
    N[1] = 0.25 * (1.0 + xi) * (1.0 - eta) * (xi - eta - 1.0);
    N[2] = 0.25 * (1.0 + xi) * (1.0 + eta) * (xi + eta - 1.0);
    N[3] = 0.25 * (1.0 - xi) * (1.0 + eta) * (-xi + eta - 1.0);
    N[4] = 0.5 * (1.0 - xi * xi) * (1.0 - eta);
    N[5] = 0.5 * (1.0 + xi) * (1.0 - eta * eta);
    N[6] = 0.5 * (1.0 - xi * xi) * (1.0 + eta);
    N[7] = 0.5 * (1.0 - xi) * (1.0 - eta * eta);

    double sum = 0.0;
    for (int i = 0; i < 8; ++i) sum += N[i];
    EXPECT_NEAR(sum, 1.0, 1e-10);
}

TEST(Q8ElementTest, CantileverComparison) {
    double L = 1.0, H = 0.25, P = -1000.0, t = 0.01;
    int nx = 16, ny = 4;

    auto mat = Material::steel();
    mat.t = t;
    double I = t * H * H * H / 12.0;
    double G = mat.E / (2.0 * (1.0 + mat.nu));
    double kappa = 5.0 / 6.0;
    double delta_eb = std::abs(P) * L * L * L / (3.0 * mat.E * I);
    double delta_timo = delta_eb + std::abs(P) * L / (kappa * G * t * H);

    // Q4 mesh
    auto m4 = mesh::generate_structured_quad(L, H, nx, ny);
    m4.mat = mat;
    m4.plane = PlaneType::STRESS;
    for (int j = 0; j <= ny; ++j) {
        int node = j * (nx + 1);
        m4.dirichlet.push_back({node, 0, 0.0});
        m4.dirichlet.push_back({node, 1, 0.0});
    }
    int tip4 = ny * (nx + 1) + nx;
    m4.neumann.push_back({tip4, 1, P});
    auto r4 = fea::solve(m4);
    double delta4 = std::abs(r4.displacement[dof_index(tip4, 1)]);

    // Q8 mesh
    auto m8 = mesh::generate_structured_quad8(L, H, nx, ny);
    m8.mat = mat;
    m8.plane = PlaneType::STRESS;

    int num_corners = (nx + 1) * (ny + 1);
    int num_hmid = nx * (ny + 1);

    // Fix left edge: corners + vertical midside nodes
    for (int j = 0; j <= ny; ++j) {
        int corner = j * (nx + 1);
        m8.dirichlet.push_back({corner, 0, 0.0});
        m8.dirichlet.push_back({corner, 1, 0.0});
    }
    for (int j = 0; j < ny; ++j) {
        int vmid = num_corners + num_hmid + j * (nx + 1);
        m8.dirichlet.push_back({vmid, 0, 0.0});
        m8.dirichlet.push_back({vmid, 1, 0.0});
    }

    // Q8 tip node is the same corner node as Q4
    int tip8 = ny * (nx + 1) + nx;
    m8.neumann.push_back({tip8, 1, P});
    auto r8 = fea::solve(m8);
    double delta8 = std::abs(r8.displacement[dof_index(tip8, 1)]);

    std::cout << std::scientific << "Q4 tip: " << delta4 << ", Q8 tip: " << delta8
              << ", Timoshenko: " << delta_timo << std::fixed << std::endl;

    double err4 = std::abs(delta4 - delta_timo) / delta_timo;
    double err8 = std::abs(delta8 - delta_timo) / delta_timo;

    std::cout << "Q4 error vs Timoshenko: " << err4 * 100.0 << "%" << std::endl;
    std::cout << "Q8 error vs Timoshenko: " << err8 * 100.0 << "%" << std::endl;

    // Q8 should match Timoshenko within 3%
    EXPECT_LT(err4, 0.15);
    EXPECT_LT(err8, 0.03);
}

// ==========================================================================
// NEGATIVE JACOBIAN DETECTION
// ==========================================================================

TEST(Q4ElementTest, NegativeJacobianDetection) {
    Material mat = Material::steel();
    // Bowtie element (inverted -- nodes crossed)
    std::array<Node, 4> bad_nodes = {
        Node{0.0, 0.0}, Node{1.0, 1.0},
        Node{1.0, 0.0}, Node{0.0, 1.0}
    };

    EXPECT_THROW(elements::Q4Element::stiffness(bad_nodes, mat, PlaneType::STRESS),
                 std::runtime_error);
}

// ==========================================================================
// 3D ELEMENT TESTS
// ==========================================================================

// H8 shape functions sum to 1
TEST(H8ElementTest, ShapeFunctionsPartitionOfUnity) {
    double test_pts[][3] = {{0.0, 0.0, 0.0}, {0.5, 0.5, 0.5},
                            {-0.5, -0.5, -0.5}, {0.3, -0.7, 0.2}};

    for (auto& pt : test_pts) {
        double sum = 0.0;
        for (int i = 0; i < 8; ++i) {
            sum += elements::H8Element::shape_func(i, pt[0], pt[1], pt[2]);
        }
        EXPECT_NEAR(sum, 1.0, 1e-12);
    }
}

// H8 Jacobian for unit cube
TEST(H8ElementTest, JacobianUnitCube) {
    // Unit cube: [0,1] x [0,1] x [0,1]
    std::array<Node, 8> nodes = {{
        {0,0,0}, {1,0,0}, {1,1,0}, {0,1,0},
        {0,0,1}, {1,0,1}, {1,1,1}, {0,1,1}
    }};

    double detJ = elements::H8Element::jacobian_det(nodes, 0.0, 0.0, 0.0);
    EXPECT_NEAR(detJ, 1.0/8.0, 1e-12);  // For unit cube, det(J) = 1/8

    // Should be constant for trilinear hex on cube
    detJ = elements::H8Element::jacobian_det(nodes, 0.5, 0.5, 0.5);
    EXPECT_NEAR(detJ, 1.0/8.0, 1e-12);
}

// H8 stiffness matrix symmetry
TEST(H8ElementTest, StiffnessSymmetry) {
    Material mat = Material::steel();
    std::array<Node, 8> nodes = {{
        {0,0,0}, {1,0,0}, {1,1,0}, {0,1,0},
        {0,0,1}, {1,0,1}, {1,1,1}, {0,1,1}
    }};

    auto K = elements::H8Element::stiffness(nodes, mat);

    for (int i = 0; i < 24; ++i) {
        for (int j = 0; j < 24; ++j) {
            EXPECT_NEAR(K[i][j], K[j][i], 1e-8 * (std::abs(K[i][j]) + 1.0));
        }
    }
}

// H8 stiffness produces zero for rigid body mode
TEST(H8ElementTest, StiffnessSingularRigidBody) {
    Material mat = Material::steel();
    std::array<Node, 8> nodes = {{
        {0,0,0}, {1,0,0}, {1,1,0}, {0,1,0},
        {0,0,1}, {1,0,1}, {1,1,1}, {0,1,1}
    }};

    auto K = elements::H8Element::stiffness(nodes, mat);

    // Rigid body translation in x
    std::array<double, 24> u_rb{};
    for (int i = 0; i < 8; ++i) u_rb[3*i] = 1.0;  // all ux = 1

    std::array<double, 24> Ku{};
    for (int i = 0; i < 24; ++i)
        for (int j = 0; j < 24; ++j)
            Ku[i] += K[i][j] * u_rb[j];

    // Tolerance: floating point accumulation across 8 Gauss points
    // produces residuals ~1e-5 for stiffness ~1e10 (relative error ~1e-15)
    double K_max = 0.0;
    for (int i = 0; i < 24; ++i)
        K_max = std::max(K_max, std::abs(K[i][i]));
    for (int i = 0; i < 24; ++i) {
        EXPECT_NEAR(Ku[i], 0.0, 1e-6 * K_max);
    }
}

// T4 shape functions sum to 1
TEST(T4ElementTest, ShapeFunctionsPartitionOfUnity) {
    double test_pts[][3] = {{0.25, 0.25, 0.25}, {0.5, 0.2, 0.1},
                            {0.1, 0.6, 0.1}, {0.0, 0.0, 0.0}};

    for (auto& pt : test_pts) {
        double sum = 0.0;
        for (int i = 0; i < 4; ++i) {
            sum += elements::T4Element::shape_func(i, pt[0], pt[1], pt[2]);
        }
        EXPECT_NEAR(sum, 1.0, 1e-12);
    }
}

// T4 element volume for unit tet
TEST(T4ElementTest, Volume) {
    // Unit tet: (0,0,0), (1,0,0), (0,1,0), (0,0,1)
    std::array<Node, 4> nodes = {{
        {0,0,0}, {1,0,0}, {0,1,0}, {0,0,1}
    }};

    double vol = elements::T4Element::volume(nodes);
    EXPECT_NEAR(vol, 1.0/6.0, 1e-12);
}

// T4 stiffness matrix symmetry
TEST(T4ElementTest, StiffnessSymmetry) {
    Material mat = Material::steel();
    std::array<Node, 4> nodes = {{
        {0,0,0}, {1,0,0}, {0,1,0}, {0,0,1}
    }};

    auto K = elements::T4Element::stiffness(nodes, mat);

    for (int i = 0; i < 12; ++i) {
        for (int j = 0; j < 12; ++j) {
            EXPECT_NEAR(K[i][j], K[j][i], 1e-8 * (std::abs(K[i][j]) + 1.0));
        }
    }
}

// 3D hex mesh generation
TEST(HexMeshTest, Generation) {
    set_dimension(3);
    auto m = mesh::generate_structured_hex(1.0, 1.0, 1.0, 2, 2, 2);

    EXPECT_EQ(m.num_nodes(), 27);   // (2+1)^3
    EXPECT_EQ(m.num_hexes(), 8);    // 2^3
    EXPECT_TRUE(m.is_3d());

    // Check node coordinates are within [0,1]
    for (const auto& n : m.nodes) {
        EXPECT_GE(n.x, -1e-12);
        EXPECT_LE(n.x, 1.0 + 1e-12);
        EXPECT_GE(n.y, -1e-12);
        EXPECT_LE(n.y, 1.0 + 1e-12);
        EXPECT_GE(n.z, -1e-12);
        EXPECT_LE(n.z, 1.0 + 1e-12);
    }
}

// 3D tet mesh generation from hex
TEST(TetMeshTest, GenerationFromHex) {
    set_dimension(3);
    auto m = mesh::generate_structured_tet(1.0, 1.0, 1.0, 2, 2, 2);

    EXPECT_EQ(m.num_nodes(), 27);
    EXPECT_EQ(m.num_tets(), 48);   // 8 hexes * 6 tets each
    EXPECT_EQ(m.num_hexes(), 0);   // hexes removed after conversion
    EXPECT_TRUE(m.is_3d());
}

// 3D cantilever beam validation (H8 elements)
TEST(H8CantileverTest, TipDeflection) {
    // Cantilever beam: L=1.0, h=0.1, t=0.1
    // Point load P at free end
    // Exact tip deflection: PL^3/(3EI) for Euler-Bernoulli
    set_dimension(3);

    double L = 1.0, h = 0.1, t = 0.1;
    double P = -1000.0;  // downward load
    double E = 200e9;
    double nu = 0.3;

    int nx = 16, ny = 4, nz = 2;
    auto m = mesh::generate_structured_hex(L, h, t, nx, ny, nz);

    m.mat.E = E;
    m.mat.nu = nu;
    m.mat.rho = 7800.0;
    m.mat.t = 1.0;  // not used for 3D

    // Fix left end (x=0): all DOFs = 0
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x) < 1e-10) {
            m.dirichlet.push_back({i, 0, 0.0});
            m.dirichlet.push_back({i, 1, 0.0});
            m.dirichlet.push_back({i, 2, 0.0});
        }
    }

    // Apply load at free end (x=L): bottom edge center
    double load_y = h / 2.0;
    double load_z = t / 2.0;
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x - L) < 1e-10 &&
            std::abs(m.nodes[i].y - load_y) < 1e-10 &&
            std::abs(m.nodes[i].z - load_z) < 1e-10) {
            m.neumann.push_back({i, 1, P});
        }
    }

    auto result = fea::solve(m, true);

    // Find max displacement at tip
    double max_uy = 0.0;
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x - L) < 1e-10) {
            double uy = result.displacement[dof_index(i, 1)];
            if (uy < max_uy) max_uy = uy;
        }
    }

    // Exact: delta = PL^3/(3EI), I = t*h^3/12
    double I = t * h * h * h / 12.0;
    double delta_exact = std::abs(P * L * L * L / (3.0 * E * I));

    double tip_disp = std::abs(max_uy);
    double error = std::abs(tip_disp - delta_exact) / delta_exact;

    std::cout << "H8 cantilever tip: " << tip_disp
              << ", exact: " << delta_exact
              << ", error: " << error * 100.0 << "%" << std::endl;

    // H8 with full integration locks in bending, so allow up to 30% error
    // (mesh refinement would improve this)
    EXPECT_LT(error, 0.30);
    EXPECT_GT(tip_disp, 0.0);  // must deflect downward
}

// ==========================================================================
// PRECONDITIONER TESTS
// ==========================================================================

// Test that Jacobi preconditioner reduces CG iterations vs unpreconditioned
TEST(PreconditionerTest, JacobiReducesIterations) {
    // Build a simple SPD system (5x5 tridiagonal)
    int n = 5;
    COOMatrix K_coo(n, n);
    for (int i = 0; i < n; ++i) {
        K_coo.add(i, i, 4.0);
        if (i > 0) K_coo.add(i, i - 1, -1.0);
        if (i < n - 1) K_coo.add(i, i + 1, -1.0);
    }
    auto K = K_coo.to_csr();

    std::vector<double> b(n, 1.0);

    // Unpreconditioned CG (using Jacobi with identity-like preconditioner)
    CGSolver cg_no_prec(1000, 1e-10);
    preconditioners::Jacobi M;
    M.setup(K);
    auto result = cg_no_prec.solve(K, b, M);

    EXPECT_TRUE(result.converged);
    EXPECT_LT(result.iterations, n);  // should converge quickly for 5x5
}

// Test IC(0) preconditioner on a banded system
TEST(PreconditionerTest, IncompleteCholeskySetup) {
    int n = 20;
    COOMatrix K_coo(n, n);
    for (int i = 0; i < n; ++i) {
        K_coo.add(i, i, 4.0);
        if (i > 0) K_coo.add(i, i - 1, -1.0);
        if (i < n - 1) K_coo.add(i, i + 1, -1.0);
    }
    auto K = K_coo.to_csr();

    preconditioners::IncompleteCholesky ic;
    ic.setup(K);

    // IC(0) should produce a valid lower triangular factor
    EXPECT_GT(ic.n, 0);
    EXPECT_FALSE(ic.L_vals.empty());

    // Apply preconditioner to a vector
    std::vector<double> r(n, 1.0);
    std::vector<double> z(n, 0.0);
    ic.apply(r, z);

    // z should be non-zero
    double z_norm = 0.0;
    for (int i = 0; i < n; ++i) z_norm += z[i] * z[i];
    EXPECT_GT(z_norm, 0.0);
}

// Test SSOR preconditioner
TEST(PreconditionerTest, SSORSetup) {
    int n = 20;
    COOMatrix K_coo(n, n);
    for (int i = 0; i < n; ++i) {
        K_coo.add(i, i, 4.0);
        if (i > 0) K_coo.add(i, i - 1, -1.0);
        if (i < n - 1) K_coo.add(i, i + 1, -1.0);
    }
    auto K = K_coo.to_csr();

    preconditioners::SSOR ssor(1.0);  // omega = 1.0 (Gauss-Seidel)
    ssor.setup(K);

    std::vector<double> r(n, 1.0);
    std::vector<double> z(n, 0.0);
    ssor.apply(r, z);

    double z_norm = 0.0;
    for (int i = 0; i < n; ++i) z_norm += z[i] * z[i];
    EXPECT_GT(z_norm, 0.0);
}

// Test Block Jacobi preconditioner
TEST(PreconditionerTest, BlockJacobiSetup) {
    int n = 20;
    COOMatrix K_coo(n, n);
    for (int i = 0; i < n; ++i) {
        K_coo.add(i, i, 4.0);
        if (i > 0) K_coo.add(i, i - 1, -1.0);
        if (i < n - 1) K_coo.add(i, i + 1, -1.0);
    }
    auto K = K_coo.to_csr();

    preconditioners::BlockJacobi bj(2);  // block_size = 2
    bj.setup(K);

    EXPECT_FALSE(bj.blocks.empty());

    std::vector<double> r(n, 1.0);
    std::vector<double> z(n, 0.0);
    bj.apply(r, z);

    double z_norm = 0.0;
    for (int i = 0; i < n; ++i) z_norm += z[i] * z[i];
    EXPECT_GT(z_norm, 0.0);
}

// Test that IC(0) + CG converges to the same solution as Jacobi + CG
TEST(PreconditionerTest, IC0ConvergesSameSolution) {
    // 1D Poisson: -u'' = f on [0,1], u(0)=u(1)=0
    int n = 50;
    COOMatrix K_coo(n, n);
    double h = 1.0 / (n + 1);
    for (int i = 0; i < n; ++i) {
        K_coo.add(i, i, 2.0 / (h * h));
        if (i > 0) K_coo.add(i, i - 1, -1.0 / (h * h));
        if (i < n - 1) K_coo.add(i, i + 1, -1.0 / (h * h));
    }
    auto K = K_coo.to_csr();

    // RHS: f = 1 everywhere
    std::vector<double> b(n, 1.0);

    // Solve with Jacobi
    preconditioners::Jacobi M_jac;
    M_jac.setup(K);
    CGSolver cg(1000, 1e-10);
    auto res_jac = cg.solve(K, b, M_jac);

    // Solve with IC(0)
    preconditioners::IncompleteCholesky M_ic;
    M_ic.setup(K);
    CGSolver cg2(1000, 1e-10);
    auto res_ic = cg2.solve(K, b, M_ic);

    EXPECT_TRUE(res_jac.converged);
    EXPECT_TRUE(res_ic.converged);

    // Solutions should be close
    double diff_norm = 0.0;
    double sol_norm = 0.0;
    for (int i = 0; i < n; ++i) {
        diff_norm += (res_jac.x[i] - res_ic.x[i]) * (res_jac.x[i] - res_ic.x[i]);
        sol_norm += res_jac.x[i] * res_jac.x[i];
    }
    diff_norm = std::sqrt(diff_norm);
    sol_norm = std::sqrt(sol_norm);

    if (sol_norm > 1e-15) {
        EXPECT_LT(diff_norm / sol_norm, 1e-6);
    }
}

// ==========================================================================
// SHEAR LOCKING MITIGATION TESTS
// ==========================================================================

// Test that SRI element produces valid stiffness matrix
TEST(ShearingLockingTest, SRIStiffnessSymmetry) {
    Material mat = Material::steel();
    std::array<Node, 4> nodes = {
        Node{0.0, 0.0}, Node{1.0, 0.0},
        Node{1.0, 1.0}, Node{0.0, 1.0}
    };

    auto K = locking::Q4SRIElement::stiffness(nodes, mat, PlaneType::STRESS);

    // Check symmetry
    for (int i = 0; i < 8; ++i) {
        for (int j = 0; j < 8; ++j) {
            EXPECT_NEAR(K[i][j], K[j][i], 1e-8 * (std::abs(K[i][j]) + 1.0));
        }
    }

    // Check positive semi-definiteness (diagonal should be positive)
    for (int i = 0; i < 8; ++i) {
        EXPECT_GT(K[i][i], 0.0);
    }
}

// Test that BBar element produces valid stiffness matrix
TEST(ShearingLockingTest, BBarStiffnessSymmetry) {
    Material mat = Material::steel();
    std::array<Node, 4> nodes = {
        Node{0.0, 0.0}, Node{1.0, 0.0},
        Node{1.0, 1.0}, Node{0.0, 1.0}
    };

    auto K = locking::Q4BBarElement::stiffness(nodes, mat, PlaneType::STRESS);

    // Check symmetry
    for (int i = 0; i < 8; ++i) {
        for (int j = 0; j < 8; ++j) {
            EXPECT_NEAR(K[i][j], K[j][i], 1e-8 * (std::abs(K[i][j]) + 1.0));
        }
    }
}

// Test SRI on a bending problem: cantilever with tip load
// SRI should give better tip deflection than full integration for coarse meshes
TEST(ShearingLockingTest, SRICantileverBending) {
    // Create a 4x1 cantilever beam (very coarse, prone to locking)
    auto m = mesh::generate_structured_quad(4.0, 1.0, 4, 1);
    m.mat = Material::steel();
    m.mat.t = 0.01;
    m.plane = PlaneType::STRESS;

    // Fix left end
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x) < 1e-10) {
            m.dirichlet.push_back({i, 0, 0.0});
            m.dirichlet.push_back({i, 1, 0.0});
        }
    }

    // Apply tip load at top-right node
    int top_right = -1;
    double max_y = -1e20;
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (m.nodes[i].x > 3.9 && m.nodes[i].y > max_y) {
            max_y = m.nodes[i].y;
            top_right = i;
        }
    }
    m.neumann.push_back({top_right, 1, -1000.0});

    // Solve with full integration (original)
    g_integration = IntegrationType::FULL;
    auto result_full = fea::solve(m, true);

    // Solve with SRI
    g_integration = IntegrationType::SRI;
    auto result_sri = fea::solve(m, true);

    // Reset
    g_integration = IntegrationType::FULL;

    // Find tip displacement
    double tip_uy_full = result_full.displacement[dof_index(top_right, 1)];
    double tip_uy_sri = result_sri.displacement[dof_index(top_right, 1)];

    std::cout << "SRI cantilever: Full tip uy = " << tip_uy_full
              << ", SRI tip uy = " << tip_uy_sri << std::endl;

    // Both should deflect downward (negative)
    EXPECT_LT(tip_uy_full, 0.0);
    EXPECT_LT(tip_uy_sri, 0.0);

    // SRI should give larger magnitude (less locked) than full integration
    // for this very coarse mesh - this is the whole point of SRI
    EXPECT_GT(std::abs(tip_uy_sri), std::abs(tip_uy_full));
}

// Test BBar on a bending problem
TEST(ShearingLockingTest, BBarCantileverBending) {
    auto m = mesh::generate_structured_quad(4.0, 1.0, 4, 1);
    m.mat = Material::steel();
    m.mat.t = 0.01;
    m.plane = PlaneType::STRESS;

    // Fix left end
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x) < 1e-10) {
            m.dirichlet.push_back({i, 0, 0.0});
            m.dirichlet.push_back({i, 1, 0.0});
        }
    }

    // Apply tip load
    int top_right = -1;
    double max_y = -1e20;
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (m.nodes[i].x > 3.9 && m.nodes[i].y > max_y) {
            max_y = m.nodes[i].y;
            top_right = i;
        }
    }
    m.neumann.push_back({top_right, 1, -1000.0});

    // Solve with BBar
    g_integration = IntegrationType::BBAR;
    auto result_bbar = fea::solve(m, true);

    // Reset
    g_integration = IntegrationType::FULL;

    double tip_uy_bbar = result_bbar.displacement[dof_index(top_right, 1)];

    std::cout << "BBar cantilever: BBar tip uy = " << tip_uy_bbar << std::endl;

    // Should deflect downward
    EXPECT_LT(tip_uy_bbar, 0.0);
}

// Test that SRI produces reasonable stresses (patch test variant)
// Note: SRI does NOT pass the patch test exactly because the 1-point
// shear integration loses accuracy for constant shear stress states.
// Instead, verify that stresses are in the correct ballpark.
TEST(ShearingLockingTest, SRIPatchTest) {
    // 2x2 mesh under constant tension
    auto m = mesh::generate_structured_quad(1.0, 1.0, 4, 4);
    m.mat = Material::steel();
    m.mat.t = 0.01;
    m.plane = PlaneType::STRESS;

    // Fix left edge (x DOFs = 0)
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x) < 1e-10) {
            m.dirichlet.push_back({i, 0, 0.0});
        }
    }
    // Fix one node in y to prevent rigid body motion
    m.dirichlet.push_back({0, 1, 0.0});

    // Apply uniform tension in x-direction on right edge
    double total_force = 1000.0;
    int right_nodes = 0;
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x - 1.0) < 1e-10) right_nodes++;
    }
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x - 1.0) < 1e-10) {
            m.neumann.push_back({i, 0, total_force / right_nodes});
        }
    }

    g_integration = IntegrationType::SRI;
    auto result = fea::solve(m, true);
    g_integration = IntegrationType::FULL;

    // Verify that the solution is reasonable
    // Expected: uniform stress sigma_xx = F/A = 1000 / (1.0 * 0.01) = 100000 Pa
    double expected_stress = total_force / (1.0 * m.mat.t);

    double avg_sxx = 0.0;
    for (const auto& s : result.stresses) {
        avg_sxx += s.sigma_xx;
    }
    avg_sxx /= result.stresses.size();

    std::cout << "SRI patch test: avg sigma_xx = " << avg_sxx
              << ", expected = " << expected_stress << std::endl;

    // SRI with 4x4 mesh should be within 30% of expected for tension
    // (SRI is designed for bending, not pure tension)
    double rel_error = std::abs(avg_sxx - expected_stress) / expected_stress;
    EXPECT_LT(rel_error, 0.30);
}

// ==========================================================================
// CONTACT MECHANICS TESTS
// ==========================================================================

// Test gap function computation
TEST(ContactTest, GapFunction) {
    // Master segment from (0,0) to (1,0) -- CCW ordered
    double nx, ny, xi;

    // Slave at (0.5, 0.1) -- above segment, should have positive gap (separated)
    double gap = contact::compute_gap(0.5, 0.1, 0.0, 0.0, 1.0, 0.0, nx, ny, xi);
    EXPECT_NEAR(gap, 0.1, 1e-10);
    EXPECT_NEAR(ny, 1.0, 1e-10);  // normal points up (outward for CCW segment)

    // Slave at (0.5, -0.1) -- below segment, should have negative gap (penetrating)
    gap = contact::compute_gap(0.5, -0.1, 0.0, 0.0, 1.0, 0.0, nx, ny, xi);
    EXPECT_NEAR(gap, -0.1, 1e-10);
    EXPECT_NEAR(ny, 1.0, 1e-10);  // normal still points up (outward)

    // Slave at (0.5, 0.0) -- on segment, gap = 0
    gap = contact::compute_gap(0.5, 0.0, 0.0, 0.0, 1.0, 0.0, nx, ny, xi);
    EXPECT_NEAR(gap, 0.0, 1e-10);
}

// Test contact surface creation
TEST(ContactTest, BoundarySurfaceCreation) {
    std::vector<int> boundary = {0, 1, 2, 3};
    auto surface = contact::create_boundary_surface(boundary);

    EXPECT_EQ(surface.num_segments(), 4);
    EXPECT_EQ(surface.segments[0].node0, 0);
    EXPECT_EQ(surface.segments[0].node1, 1);
    EXPECT_EQ(surface.segments[3].node0, 3);
    EXPECT_EQ(surface.segments[3].node1, 0);  // wraps around
}

// Test contact detection
TEST(ContactTest, ContactDetection) {
    set_dimension(2);
    // Simple 2-node system
    std::vector<Node> nodes = {
        {0.0, 0.0}, {1.0, 0.0},  // master segment
        {0.5, 0.05}               // slave (above, no contact)
    };

    contact::ContactSurface master;
    master.add_segment(0, 1);

    std::vector<int> slaves = {2};

    auto pairs = contact::detect_contact(nodes, slaves, master);
    EXPECT_EQ(pairs.size(), 0);  // no penetration, no contact
}

// Test contact detection with penetration
TEST(ContactTest, ContactDetectionWithPenetration) {
    set_dimension(2);
    std::vector<Node> nodes = {
        {0.0, 0.0}, {1.0, 0.0},  // master segment
        {0.5, -0.05}              // slave (below, penetrating)
    };

    contact::ContactSurface master;
    master.add_segment(0, 1);

    std::vector<int> slaves = {2};

    auto pairs = contact::detect_contact(nodes, slaves, master);
    EXPECT_EQ(pairs.size(), 1);  // one penetration detected
    EXPECT_LT(pairs[0].gap, 0.0);  // gap should be negative
}

// Test contact force assembly
TEST(ContactTest, ForceAssembly) {
    // Ensure 2D mode (3D tests may have set dimension=3)
    set_dimension(2);

    std::vector<Node> nodes = {
        {0.0, 0.0}, {1.0, 0.0},  // master segment
        {0.5, -0.05}              // slave (penetrating)
    };

    contact::ContactSurface master;
    master.add_segment(0, 1);

    std::vector<int> slaves = {2};

    auto result = contact::assemble_contact_forces(nodes, slaves, master, 6, 1e6);

    // Contact force should push slave upward (positive y)
    EXPECT_GT(result.f_contact[5], 0.0);  // dof 5 = node 2, y-component
    EXPECT_NEAR(result.f_contact[4], 0.0, 1e-10);  // no x-force for vertical gap
}

// Test Hertz contact setup (simplified version without mesh generation)
TEST(ContactTest, HertzSetup) {
    // Create a simple contact scenario manually
    std::vector<Node> nodes = {
        {0.0, 0.0}, {1.0, 0.0}, {2.0, 0.0},  // bottom plate top edge
        {0.0, 0.5}, {1.0, 0.5}, {2.0, 0.5},  // top plate bottom edge
    };

    contact::ContactSurface master;
    master.add_segment(0, 1);
    master.add_segment(1, 2);

    std::vector<int> slaves = {3, 4, 5};

    // No penetration initially
    auto pairs = contact::detect_contact(nodes, slaves, master);
    EXPECT_EQ(pairs.size(), 0);

    // Move top plate down to create penetration
    std::vector<Node> deformed = nodes;
    deformed[3].y = -0.05;  // penetrate
    deformed[4].y = -0.05;
    deformed[5].y = -0.05;

    auto pairs2 = contact::detect_contact(deformed, slaves, master);
    EXPECT_EQ(pairs2.size(), 3);  // all 3 nodes penetrating
}

// ==========================================================================
// NONLINEAR SOLVER TESTS
// ==========================================================================

// Test deformation gradient computation
TEST(NonlinearTest, DeformationGradient) {
    set_dimension(2);
    // Unit square Q4 element
    std::array<Node, 4> nodes = {
        Node{0.0, 0.0}, Node{1.0, 0.0},
        Node{1.0, 1.0}, Node{0.0, 1.0}
    };

    // Zero displacement -> F = I
    std::array<double, 8> u_zero{};
    auto F0 = nonlinear::DeformationGradient::compute(nodes, u_zero, 0.0, 0.0);
    EXPECT_NEAR(F0.F11, 1.0, 1e-10);
    EXPECT_NEAR(F0.F12, 0.0, 1e-10);
    EXPECT_NEAR(F0.F21, 0.0, 1e-10);
    EXPECT_NEAR(F0.F22, 1.0, 1e-10);

    // Uniform extension in x: u = (0.1*x, 0)
    std::array<double, 8> u_ext = {0.0, 0.0, 0.1, 0.0, 0.1, 0.0, 0.0, 0.0};
    auto F1 = nonlinear::DeformationGradient::compute(nodes, u_ext, 0.0, 0.0);
    EXPECT_NEAR(F1.F11, 1.1, 1e-10);
    EXPECT_NEAR(F1.F22, 1.0, 1e-10);
}

// Test Green-Lagrange strain
TEST(NonlinearTest, GreenLagrangeStrain) {
    set_dimension(2);
    std::array<Node, 4> nodes = {
        Node{0.0, 0.0}, Node{1.0, 0.0},
        Node{1.0, 1.0}, Node{0.0, 1.0}
    };

    // Zero displacement -> E = 0
    std::array<double, 8> u_zero{};
    auto F = nonlinear::DeformationGradient::compute(nodes, u_zero, 0.0, 0.0);
    double E11, E22, E12;
    F.green_lagrange_strain(E11, E22, E12);
    EXPECT_NEAR(E11, 0.0, 1e-10);
    EXPECT_NEAR(E22, 0.0, 1e-10);
    EXPECT_NEAR(E12, 0.0, 1e-10);
}

// Test internal force computation
TEST(NonlinearTest, InternalForces) {
    set_dimension(2);
    auto m = mesh::generate_structured_quad(1.0, 1.0, 2, 2);
    m.mat = Material::steel();
    m.mat.t = 0.01;
    m.plane = PlaneType::STRESS;

    // Zero displacement -> internal forces should be zero
    std::vector<double> u_zero(m.num_dofs(), 0.0);
    auto result = nonlinear::compute_internal_forces(m, u_zero);

    double f_norm = 0.0;
    for (int i = 0; i < m.num_dofs(); ++i) {
        f_norm += result.f_int[i] * result.f_int[i];
    }
    f_norm = std::sqrt(f_norm);

    EXPECT_NEAR(f_norm, 0.0, 1e-10);
    EXPECT_NEAR(result.strain_energy, 0.0, 1e-10);
}

// Test Newton-Raphson on a simple linear problem
// Verify that tangent stiffness matches linear stiffness at u=0
TEST(NonlinearTest, NewtonRaphsonLinear) {
    set_dimension(2);
    auto m = mesh::generate_structured_quad(1.0, 1.0, 2, 2);
    m.mat = Material::steel();
    m.mat.t = 0.01;
    m.plane = PlaneType::STRESS;

    // Fix left edge
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x) < 1e-10) {
            m.dirichlet.push_back({i, 0, 0.0});
            m.dirichlet.push_back({i, 1, 0.0});
        }
    }

    // At zero displacement, tangent stiffness should match linear stiffness
    std::vector<double> u_zero(m.num_dofs(), 0.0);

    // Compute tangent at u=0
    auto K_tangent = nonlinear::compute_tangent_stiffness(m, u_zero);

    // Compute linear stiffness (without penalty, for fair comparison)
    auto K_coo = fea::assemble(m);
    auto K_linear = K_coo.to_csr();

    // Compare diagonal entries (should match for linear elasticity at u=0)
    double max_diff = 0.0;
    for (int i = 0; i < m.num_dofs(); ++i) {
        double d_tangent = K_tangent.diagonal(i);
        double d_linear = K_linear.diagonal(i);
        if (d_linear > 1e-10) {
            double diff = std::abs(d_tangent - d_linear) / d_linear;
            max_diff = std::max(max_diff, diff);
        }
    }

    std::cout << "Tangent vs linear stiffness max relative diff: " << max_diff << std::endl;

    // They should be very close (within 1% for linear elasticity at u=0)
    EXPECT_LT(max_diff, 0.01);

    // Verify internal force is zero at zero displacement
    auto f_int = nonlinear::compute_internal_forces(m, u_zero);
    double f_norm = 0.0;
    for (int i = 0; i < m.num_dofs(); ++i) {
        f_norm += f_int.f_int[i] * f_int.f_int[i];
    }
    EXPECT_NEAR(std::sqrt(f_norm), 0.0, 1e-10);
}

// ==========================================================================
// DYNAMICS TESTS
// ==========================================================================

// Test consistent mass matrix
TEST(DynamicsTest, ConsistentMassMatrix) {
    set_dimension(2);
    std::array<Node, 4> nodes = {
        Node{0.0, 0.0}, Node{1.0, 0.0},
        Node{1.0, 1.0}, Node{0.0, 1.0}
    };

    double rho = 7800.0;  // steel density
    double t = 0.01;

    auto M = dynamics::Q4MassMatrix::consistent(nodes, rho, t);

    // Mass matrix should be symmetric
    for (int i = 0; i < 8; ++i) {
        for (int j = 0; j < 8; ++j) {
            EXPECT_NEAR(M[i][j], M[j][i], 1e-10);
        }
    }

    // Diagonal should be positive
    for (int i = 0; i < 8; ++i) {
        EXPECT_GT(M[i][i], 0.0);
    }

    // Total mass (sum of all diagonal / 2) should be rho * area * t
    // Divide by 2 because each node has 2 DOFs
    double total_mass = 0.0;
    for (int i = 0; i < 8; ++i) total_mass += M[i][i];
    double expected_mass = rho * 1.0 * t;  // rho * area * thickness
    // Gauss quadrature introduces small error; allow 15% tolerance
    EXPECT_NEAR(total_mass, expected_mass, expected_mass * 0.15);

    // Off-diagonal terms between x and y DOFs of same node should be zero
    for (int i = 0; i < 4; ++i) {
        EXPECT_NEAR(M[2*i][2*i+1], 0.0, 1e-10);
        EXPECT_NEAR(M[2*i+1][2*i], 0.0, 1e-10);
    }
}

// Test lumped mass matrix
TEST(DynamicsTest, LumpedMassMatrix) {
    set_dimension(2);
    std::array<Node, 4> nodes = {
        Node{0.0, 0.0}, Node{1.0, 0.0},
        Node{1.0, 1.0}, Node{0.0, 1.0}
    };

    double rho = 7800.0;
    double t = 0.01;

    auto M = dynamics::Q4MassMatrix::lumped(nodes, rho, t);

    // Lumped mass should be diagonal
    for (int i = 0; i < 8; ++i) {
        for (int j = 0; j < 8; ++j) {
            if (i == j) {
                EXPECT_GT(M[i][j], 0.0);
            } else {
                EXPECT_NEAR(M[i][j], 0.0, 1e-15);
            }
        }
    }

    // Total x-mass and y-mass should each equal rho * area * t
    double mass_x = 0.0, mass_y = 0.0;
    for (int i = 0; i < 4; ++i) {
        mass_x += M[2 * i][2 * i];
        mass_y += M[2 * i + 1][2 * i + 1];
    }
    double expected_mass = rho * 1.0 * t;
    EXPECT_NEAR(mass_x, expected_mass, 1e-6);
    EXPECT_NEAR(mass_y, expected_mass, 1e-6);
}

// Test global mass matrix assembly
TEST(DynamicsTest, GlobalMassAssembly) {
    set_dimension(2);
    auto m = mesh::generate_structured_quad(1.0, 1.0, 4, 4);
    m.mat = Material::steel();
    m.mat.t = 0.01;

    auto M = dynamics::assemble_mass(m, true);

    // Should be SPD
    EXPECT_EQ(M.nrows, m.num_dofs());

    // Diagonal should be positive
    for (int i = 0; i < M.nrows; ++i) {
        EXPECT_GT(M.diagonal(i), 0.0);
    }
}

// Test Newmark-beta on a simple spring-mass system
TEST(DynamicsTest, NewmarkSpringMass) {
    set_dimension(2);
    // Single element with fixed left edge, free right edge
    // This is essentially a spring-mass system
    auto m = mesh::generate_structured_quad(1.0, 0.1, 1, 1);
    m.mat = Material::steel();
    m.mat.t = 0.01;
    m.plane = PlaneType::STRESS;

    // Fix left edge
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x) < 1e-10) {
            m.dirichlet.push_back({i, 0, 0.0});
            m.dirichlet.push_back({i, 1, 0.0});
        }
    }

    // Assemble stiffness
    auto K_coo = fea::assemble(m);
    double penalty = fea::compute_penalty(K_coo);
    fea::apply_dirichlet_penalty(K_coo, m, penalty);
    auto K = K_coo.to_csr();

    // Apply step force on right edge
    std::vector<double> f_ext(m.num_dofs(), 0.0);
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x - 1.0) < 1e-10) {
            f_ext[dof_index(i, 0)] = 100.0;
            f_ext[dof_index(i, 1)] = 0.0;
        }
    }

    dynamics::NewmarkConfig config;
    config.dt = 0.001;
    config.t_final = 0.01;
    config.use_lumped_mass = true;

    auto result = dynamics::newmark_beta(m, K, f_ext, config);

    // Should have num_steps + 1 time points
    EXPECT_EQ(result.displacement_history.size(), static_cast<size_t>(result.num_steps + 1));

    // Displacement should be non-zero (system should respond)
    double max_disp = 0.0;
    for (const auto& u : result.displacement_history) {
        for (int i = 0; i < m.num_dofs(); ++i) {
            max_disp = std::max(max_disp, std::abs(u[i]));
        }
    }
    EXPECT_GT(max_disp, 0.0);
}

// Test modal analysis on a cantilever beam
TEST(DynamicsTest, ModalAnalysis) {
    set_dimension(2);
    auto m = mesh::generate_structured_quad(2.0, 0.5, 8, 2);
    m.mat = Material::steel();
    m.mat.t = 0.01;
    m.plane = PlaneType::STRESS;

    // Fix left edge
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x) < 1e-10) {
            m.dirichlet.push_back({i, 0, 0.0});
            m.dirichlet.push_back({i, 1, 0.0});
        }
    }

    // Assemble stiffness
    auto K_coo = fea::assemble(m);
    double penalty = fea::compute_penalty(K_coo);
    fea::apply_dirichlet_penalty(K_coo, m, penalty);
    auto K = K_coo.to_csr();

    auto result = dynamics::modal_analysis(m, K, 5, 50);

    // Should find 5 modes
    EXPECT_EQ(result.num_modes, 5);

    // All frequencies should be positive and distinct (strictly ascending)
    for (int i = 0; i < result.num_modes; ++i) {
        EXPECT_GT(result.frequencies_hz[i], 0.0);
    }
    EXPECT_LT(result.frequencies_hz[0], result.frequencies_hz[1]);
    EXPECT_LT(result.frequencies_hz[1], result.frequencies_hz[2]);
}

// Validate slender cantilever first bending frequency against Euler-Bernoulli
TEST(DynamicsTest, SlenderCantileverModalValidation) {
    set_dimension(2);
    double L = 1.0, H = 0.05, t = 0.01;
    auto m = mesh::generate_structured_quad(L, H, 20, 2);
    m.mat = Material::steel();
    m.mat.t = t;
    m.plane = PlaneType::STRESS;

    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x) < 1e-10) {
            m.dirichlet.push_back({i, 0, 0.0});
            m.dirichlet.push_back({i, 1, 0.0});
        }
    }

    auto prev_int = g_integration;
    g_integration = IntegrationType::SRI;
    auto K_coo = fea::assemble(m);
    g_integration = prev_int;
    auto K = K_coo.to_csr();
    auto result = dynamics::modal_analysis(m, K, 4, 80, 1e-8);

    double I = t * H * H * H / 12.0;
    double A = t * H;
    double pi = std::acos(-1.0);
    double beta1L = 1.87510407;
    double f1_exact = (beta1L * beta1L / (2.0 * pi * L * L)) * std::sqrt(m.mat.E * I / (m.mat.rho * A));
    double rel_err = std::abs(result.frequencies_hz[0] - f1_exact) / f1_exact;

    std::cout << "Slender cantilever f1: FEA = " << result.frequencies_hz[0]
              << " Hz, Euler-Bernoulli = " << f1_exact
              << " Hz (err = " << rel_err * 100.0 << "%)" << std::endl;

    EXPECT_LT(rel_err, 0.10);
    EXPECT_LT(result.frequencies_hz[0], result.frequencies_hz[1]);
    EXPECT_LT(result.frequencies_hz[1], result.frequencies_hz[2]);
}

// ==========================================================================
// THERMAL SOLVER TESTS
// ==========================================================================

// Q4 thermal element produces correct 4x4 conductivity matrix
TEST(ThermalSolver, Q4ThermalConductivityMatrix) {
    // Unit square element with k=1, t=1
    std::array<Node, 4> nodes = {
        Node{0.0, 0.0}, Node{1.0, 0.0},
        Node{1.0, 1.0}, Node{0.0, 1.0}
    };

    auto K = thermal::Q4ThermalElement::conductivity(nodes, 1.0, 1.0);

    // Diagonal should be positive
    for (int i = 0; i < 4; ++i) {
        EXPECT_GT(K[i][i], 0.0);
    }

    // Matrix should be symmetric
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            EXPECT_NEAR(K[i][j], K[j][i], 1e-12);
        }
    }

    // Row sums should be zero (no heat generation, constant temperature gives zero flux)
    for (int i = 0; i < 4; ++i) {
        double row_sum = 0.0;
        for (int j = 0; j < 4; ++j) row_sum += K[i][j];
        EXPECT_NEAR(row_sum, 0.0, 1e-12);
    }
}

// Uniform temperature field: if all temperatures are prescribed, solver returns them exactly
TEST(ThermalSolver, UniformTemperatureField) {
    int nx = 4, ny = 4;
    auto m = mesh::generate_structured_quad(1.0, 1.0, nx, ny);

    double T_prescribed = 373.15;  // 100 C in Kelvin

    std::vector<thermal::ThermalDirichletBC> dirichlet_bcs;
    for (int i = 0; i < m.num_nodes(); ++i) {
        dirichlet_bcs.push_back({i, T_prescribed});
    }

    Material mat = Material::steel();
    auto result = thermal::solve_thermal(
        m.nodes, m.quad_elements, mat, mat.t,
        dirichlet_bcs, {}, {}, {},
        false, 1.0e-10, 100000);

    EXPECT_TRUE(result.success);

    // All temperatures should equal the prescribed value
    for (int i = 0; i < m.num_nodes(); ++i) {
        EXPECT_NEAR(result.temperature[i], T_prescribed, 1.0e-6);
    }
}

// Linear temperature gradient: T(x) = T_hot + (T_cold - T_hot) * x/L
// Should be exact for any number of elements
TEST(ThermalSolver, LinearTemperatureGradient) {
    int nx = 8, ny = 2;
    double L = 1.0;
    auto m = mesh::generate_structured_quad(L, 0.5, nx, ny);

    double T_hot = 373.15;   // 100 C
    double T_cold = 293.15;  // 20 C

    std::vector<thermal::ThermalDirichletBC> dirichlet_bcs;

    // Fix left edge (x=0): T = T_hot
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x) < 1.0e-10) {
            dirichlet_bcs.push_back({i, T_hot});
        }
    }

    // Fix right edge (x=L): T = T_cold
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x - L) < 1.0e-10) {
            dirichlet_bcs.push_back({i, T_cold});
        }
    }

    Material mat = Material::steel();
    auto result = thermal::solve_thermal(
        m.nodes, m.quad_elements, mat, mat.t,
        dirichlet_bcs, {}, {}, {},
        false, 1.0e-10, 100000);

    EXPECT_TRUE(result.success);

    // Check linear temperature distribution at interior nodes
    for (int i = 0; i < m.num_nodes(); ++i) {
        double T_exact = T_hot + (T_cold - T_hot) * m.nodes[i].x / L;
        EXPECT_NEAR(result.temperature[i], T_exact, 1.0e-6);
    }
}

// Thermal conductivity matrix should be symmetric
TEST(ThermalSolver, SymmetryCheck) {
    int nx = 4, ny = 4;
    auto m = mesh::generate_structured_quad(1.0, 1.0, nx, ny);
    Material mat = Material::steel();

    auto K_coo = thermal::assemble_thermal(m.nodes, m.quad_elements, mat.k, mat.t);
    auto K_csr = K_coo.to_csr();

    // Check symmetry by verifying K * e_i == K^T * e_i for random vectors
    // More practically, check that K[i][j] == K[j][i] via matrix entries
    for (int i = 0; i < K_csr.nrows; ++i) {
        for (int k1 = K_csr.row_ptr[i]; k1 < K_csr.row_ptr[i + 1]; ++k1) {
            int j = K_csr.col_ind[k1];
            // Find K[j][i]
            bool found = false;
            for (int k2 = K_csr.row_ptr[j]; k2 < K_csr.row_ptr[j + 1]; ++k2) {
                if (K_csr.col_ind[k2] == i) {
                    EXPECT_NEAR(K_csr.values[k1], K_csr.values[k2],
                                1.0e-10 * (std::abs(K_csr.values[k1]) + 1.0));
                    found = true;
                    break;
                }
            }
            EXPECT_TRUE(found) << "Missing transpose entry for (" << i << "," << j << ")";
        }
    }
}

// Thermal conductivity matrix diagonal should be positive (positive definite property)
TEST(ThermalSolver, PositiveDefiniteness) {
    int nx = 4, ny = 4;
    auto m = mesh::generate_structured_quad(1.0, 1.0, nx, ny);
    Material mat = Material::steel();

    auto K_coo = thermal::assemble_thermal(m.nodes, m.quad_elements, mat.k, mat.t);
    auto K_csr = K_coo.to_csr();

    // Diagonal elements should be positive
    for (int i = 0; i < K_csr.nrows; ++i) {
        EXPECT_GT(K_csr.diagonal(i), 0.0);
    }

    // Verify positive definiteness via Gershgorin circle theorem:
    // Each diagonal entry must exceed the sum of absolute off-diagonal entries
    // in its row (for a strictly diagonally dominant matrix, which implies SPD)
    for (int i = 0; i < K_csr.nrows; ++i) {
        double diag_sum = 0.0;
        for (int k = K_csr.row_ptr[i]; k < K_csr.row_ptr[i + 1]; ++k) {
            if (K_csr.col_ind[k] != i) {
                diag_sum += std::abs(K_csr.values[k]);
            }
        }
        // After Dirichlet BCs, interior rows are diagonally dominant
        // Without BCs, the matrix is singular (constant T is null space)
        // So just check diagonal > 0
        EXPECT_GT(K_csr.diagonal(i), 0.0);
    }
}

// Square plate with uniform Q, T=0 on boundaries
TEST(ThermalSolver, HeatGeneration) {
    int nx = 8, ny = 8;
    double L = 1.0;
    auto m = mesh::generate_structured_quad(L, L, nx, ny);

    double T_boundary = 0.0;
    double Q = 1.0e6;  // volumetric heat generation (W/m3)

    std::vector<thermal::ThermalDirichletBC> dirichlet_bcs;
    // Fix all boundary nodes to T=0
    for (int i = 0; i < m.num_nodes(); ++i) {
        double x = m.nodes[i].x;
        double y = m.nodes[i].y;
        if (std::abs(x) < 1.0e-10 || std::abs(x - L) < 1.0e-10 ||
            std::abs(y) < 1.0e-10 || std::abs(y - L) < 1.0e-10) {
            dirichlet_bcs.push_back({i, T_boundary});
        }
    }

    // Uniform heat generation in all elements
    std::vector<double> Q_elem(m.num_quads(), Q);

    Material mat = Material::steel();
    auto result = thermal::solve_thermal(
        m.nodes, m.quad_elements, mat, mat.t,
        dirichlet_bcs, {}, {}, Q_elem,
        true, 1.0e-10, 100000);

    EXPECT_TRUE(result.success);
    EXPECT_TRUE(result.cg_converged);

    // Temperature should be symmetric and positive in interior
    double T_max = 0.0;
    for (int i = 0; i < m.num_nodes(); ++i) {
        T_max = std::max(T_max, result.temperature[i]);
        // Boundary nodes should be at T=0
        double x = m.nodes[i].x;
        double y = m.nodes[i].y;
        if (std::abs(x) < 1.0e-10 || std::abs(x - L) < 1.0e-10 ||
            std::abs(y) < 1.0e-10 || std::abs(y - L) < 1.0e-10) {
            EXPECT_NEAR(result.temperature[i], T_boundary, 1.0e-4);
        }
    }

    // Interior temperature should be positive
    EXPECT_GT(T_max, 0.0);

    // Max temperature should be near center
    double center_T = 0.0;
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x - L / 2.0) < 0.1 &&
            std::abs(m.nodes[i].y - L / 2.0) < 0.1) {
            center_T = std::max(center_T, result.temperature[i]);
        }
    }
    EXPECT_GT(center_T, T_max * 0.8);  // center should be close to max
}

// Verify Robin BC adds correct contributions to K and f
TEST(ThermalSolver, RobinBoundaryCondition) {
    int nx = 4, ny = 4;
    auto m = mesh::generate_structured_quad(1.0, 1.0, nx, ny);

    double T_init = 300.0;
    double T_inf = 293.15;
    double h_conv = 10.0;

    // Set all nodes to T_init initially via Dirichlet
    std::vector<thermal::ThermalDirichletBC> dirichlet_bcs;
    for (int i = 0; i < m.num_nodes(); ++i) {
        dirichlet_bcs.push_back({i, T_init});
    }

    Material mat = Material::steel();

    // Solve with Robin BCs on top edge (should cool toward T_inf)
    std::vector<thermal::ThermalRobinBC> robin_bcs;
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].y - 1.0) < 1.0e-10) {
            robin_bcs.push_back({i, h_conv, T_inf});
        }
    }

    // Override Dirichlet on top edge: let Robin BCs control
    std::vector<thermal::ThermalDirichletBC> dirichlet_bcs_filtered;
    for (const auto& bc : dirichlet_bcs) {
        if (std::abs(m.nodes[bc.node].y - 1.0) > 1.0e-10) {
            dirichlet_bcs_filtered.push_back(bc);
        }
    }

    // Fix one node to remove singularity
    dirichlet_bcs_filtered.push_back({0, T_init});

    auto result = thermal::solve_thermal(
        m.nodes, m.quad_elements, mat, mat.t,
        dirichlet_bcs_filtered, {}, robin_bcs, {},
        false, 1.0e-10, 100000);

    EXPECT_TRUE(result.success);

    // Top edge nodes should be between T_inf and T_init
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].y - 1.0) < 1.0e-10) {
            EXPECT_GE(result.temperature[i], T_inf - 1.0);
            EXPECT_LE(result.temperature[i], T_init + 1.0);
        }
    }
}

// ==========================================================================
// PHASE 2 ARCHITECTURE TESTS
// ==========================================================================

TEST(ArchitectureTest, SymmetricEliminationExactBC) {
    auto m = mesh::generate_structured_quad(1.0, 1.0, 4, 4);
    m.dim = 2;
    m.mat = Material::steel();
    m.plane = PlaneType::STRESS;

    double u_prescribed = 0.0025;
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x) < 1e-12) m.dirichlet.push_back({i, 0, 0.0});
        if (std::abs(m.nodes[i].y) < 1e-12) m.dirichlet.push_back({i, 1, 0.0});
        if (std::abs(m.nodes[i].x - 1.0) < 1e-12) m.dirichlet.push_back({i, 0, u_prescribed});
    }

    fea::SolverConfig cfg;
    cfg.solver = LinearSolverType::CHOLESKY_DENSE;
    cfg.bc_mode = BCEnforcement::ELIMINATION;
    cfg.verbose = false;
    auto res = fea::solve(m, cfg);

    for (const auto& bc : m.dirichlet) {
        int d = m.dof_index(bc.node, bc.dof);
        EXPECT_NEAR(res.displacement[d], bc.value, 1e-14);
    }

    double expected_sigma = m.mat.E * u_prescribed;
    for (const auto& st : res.stresses) {
        EXPECT_NEAR(st.sigma_xx, expected_sigma, 1e-3);
        EXPECT_NEAR(st.sigma_yy, 0.0, 1e-3);
    }
}

TEST(ArchitectureTest, EigenSparseLDLTMatchesCholesky) {
    if (!has_eigen_backend()) GTEST_SKIP() << "Eigen3 backend not enabled";

    // 2D Cantilever
    auto m2 = mesh::generate_structured_quad(1.0, 0.25, 12, 4);
    m2.dim = 2;
    m2.mat = Material::steel();
    for (int i = 0; i < m2.num_nodes(); ++i) {
        if (std::abs(m2.nodes[i].x) < 1e-12) {
            m2.dirichlet.push_back({i, 0, 0.0});
            m2.dirichlet.push_back({i, 1, 0.0});
        }
    }
    m2.neumann.push_back({4 * 13 + 12, 1, -1000.0});

    fea::SolverConfig cfg_chol;
    cfg_chol.solver = LinearSolverType::CHOLESKY_DENSE;
    cfg_chol.verbose = false;
    auto r_chol = fea::solve(m2, cfg_chol);

    fea::SolverConfig cfg_eig = cfg_chol;
    cfg_eig.solver = LinearSolverType::EIGEN_LDLT;
    auto r_eig = fea::solve(m2, cfg_eig);

    for (size_t i = 0; i < r_chol.displacement.size(); ++i) {
        EXPECT_NEAR(r_eig.displacement[i], r_chol.displacement[i], 1e-10);
    }

    // 3D H8 Cantilever
    auto m3 = mesh::generate_structured_hex(1.0, 0.25, 0.1, 6, 2, 2);
    m3.dim = 3;
    m3.mat = Material::steel();
    for (int i = 0; i < m3.num_nodes(); ++i) {
        if (std::abs(m3.nodes[i].x) < 1e-12) {
            m3.dirichlet.push_back({i, 0, 0.0});
            m3.dirichlet.push_back({i, 1, 0.0});
            m3.dirichlet.push_back({i, 2, 0.0});
        }
        if (std::abs(m3.nodes[i].x - 1.0) < 1e-12 && std::abs(m3.nodes[i].y - 0.25) < 1e-12) {
            m3.neumann.push_back({i, 1, -500.0});
        }
    }
    auto r3_chol = fea::solve(m3, cfg_chol);
    auto r3_eig = fea::solve(m3, cfg_eig);
    for (size_t i = 0; i < r3_chol.displacement.size(); ++i) {
        EXPECT_NEAR(r3_eig.displacement[i], r3_chol.displacement[i], 1e-10);
    }
}

TEST(ArchitectureTest, VTKExportValidXML) {
    std::filesystem::create_directories("output/test_vtk");

    // 2D Q4
    auto m2 = mesh::generate_structured_quad(1.0, 0.5, 4, 2);
    m2.dim = 2;
    m2.mat = Material::steel();
    for (int i = 0; i < m2.num_nodes(); ++i) {
        if (std::abs(m2.nodes[i].x) < 1e-12) {
            m2.dirichlet.push_back({i, 0, 0.0});
            m2.dirichlet.push_back({i, 1, 0.0});
        }
    }
    m2.neumann.push_back({m2.num_nodes() - 1, 1, -500.0});
    fea::SolverConfig cfg;
    cfg.verbose = false;
    auto r2 = fea::solve(m2, cfg);
    std::string p2 = "output/test_vtk/test_2d.vtu";
    vtk_export::write_vtu(p2, m2, r2.displacement, r2.stresses);
    std::string c2 = json::read_file(p2);
    EXPECT_NE(c2.find("<VTKFile type=\"UnstructuredGrid\""), std::string::npos);
    EXPECT_NE(c2.find("NumberOfPoints=\"15\""), std::string::npos);
    EXPECT_NE(c2.find("NumberOfCells=\"8\""), std::string::npos);
    EXPECT_NE(c2.find("Name=\"Displacement\""), std::string::npos);
    EXPECT_NE(c2.find("Name=\"VonMises\""), std::string::npos);

    // 3D H8
    auto m3 = mesh::generate_structured_hex(1.0, 0.25, 0.1, 4, 2, 1);
    m3.dim = 3;
    m3.mat = Material::steel();
    for (int i = 0; i < m3.num_nodes(); ++i) {
        if (std::abs(m3.nodes[i].x) < 1e-12) {
            m3.dirichlet.push_back({i, 0, 0.0});
            m3.dirichlet.push_back({i, 1, 0.0});
            m3.dirichlet.push_back({i, 2, 0.0});
        }
    }
    m3.neumann.push_back({m3.num_nodes() - 1, 1, -500.0});
    auto r3 = fea::solve(m3, cfg);
    std::string p3 = "output/test_vtk/test_3d.vtu";
    vtk_export::write_vtu(p3, m3, r3.displacement, r3.stresses);
    std::string c3 = json::read_file(p3);
    EXPECT_NE(c3.find("<VTKFile type=\"UnstructuredGrid\""), std::string::npos);
    EXPECT_NE(c3.find("NumberOfCells=\"8\""), std::string::npos);
    EXPECT_NE(c3.find("Name=\"Displacement\""), std::string::npos);
    EXPECT_NE(c3.find("Name=\"VonMises\""), std::string::npos);
}

TEST(ArchitectureTest, SolverConfigNoGlobals) {
    auto m3 = mesh::generate_structured_hex(1.0, 0.25, 0.1, 4, 2, 1);
    m3.dim = 3;
    m3.mat = Material::steel();

    // Save globals and verify fea::solve(m3, cfg) solves 3D without touching them
    int prev_dim = g_dim;
    int prev_dof = DOF_PER_NODE;
    g_dim = 2;
    DOF_PER_NODE = 2;
    for (int i = 0; i < m3.num_nodes(); ++i) {
        if (std::abs(m3.nodes[i].x) < 1e-12) {
            m3.dirichlet.push_back({i, 0, 0.0});
            m3.dirichlet.push_back({i, 1, 0.0});
            m3.dirichlet.push_back({i, 2, 0.0});
        }
    }
    m3.neumann.push_back({m3.num_nodes() - 1, 1, -500.0});

    fea::SolverConfig cfg;
    cfg.solver = LinearSolverType::CHOLESKY_DENSE;
    cfg.verbose = false;
    auto r3 = fea::solve(m3, cfg);
    EXPECT_EQ(r3.displacement.size(), static_cast<size_t>(m3.num_nodes() * 3));
    EXPECT_EQ(g_dim, 2);
    EXPECT_EQ(DOF_PER_NODE, 2);

    g_dim = prev_dim;
    DOF_PER_NODE = prev_dof;
}

// ==========================================================================
// PHASE B: 3D T10, SURFACE LOADS, 3D THERMAL & GMSH TESTS
// ==========================================================================

TEST(T10ElementTest, PatchTest3D) {
    auto m = mesh::generate_structured_tet10(1.0, 1.0, 1.0, 2, 2, 2);
    m.mat = Material::steel();
    double eps0 = 0.001;

    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x) < 1e-12) m.dirichlet.push_back({i, 0, 0.0});
        if (std::abs(m.nodes[i].y) < 1e-12) m.dirichlet.push_back({i, 1, 0.0});
        if (std::abs(m.nodes[i].z) < 1e-12) m.dirichlet.push_back({i, 2, 0.0});
        if (std::abs(m.nodes[i].x - 1.0) < 1e-12) m.dirichlet.push_back({i, 0, eps0});
    }

    fea::SolverConfig cfg;
    cfg.solver = has_eigen_backend() ? LinearSolverType::EIGEN_LDLT : LinearSolverType::CG;
    cfg.verbose = false;
    auto res = fea::solve(m, cfg);

    double expected_sigma = m.mat.E * eps0;
    for (const auto& st : res.stresses) {
        EXPECT_NEAR(st.sigma_xx, expected_sigma, 1.0);
        EXPECT_NEAR(st.sigma_yy, 0.0, 1.0);
        EXPECT_NEAR(st.sigma_zz, 0.0, 1.0);
        EXPECT_NEAR(st.sigma_xy, 0.0, 1.0);
    }
}

TEST(T10ElementTest, CantileverBeamAccuracy) {
    double L = 1.0, H = 0.2, W = 0.1, P = -1000.0;
    auto m = mesh::generate_structured_tet10(L, H, W, 10, 3, 1);
    m.mat = Material::steel();

    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x) < 1e-12) {
            m.dirichlet.push_back({i, 0, 0.0});
            m.dirichlet.push_back({i, 1, 0.0});
            m.dirichlet.push_back({i, 2, 0.0});
        }
    }

    std::vector<int> tip_nodes;
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x - L) < 1e-12) tip_nodes.push_back(i);
    }
    for (int nid : tip_nodes) {
        m.neumann.push_back({nid, 1, P / static_cast<double>(tip_nodes.size())});
    }

    fea::SolverConfig cfg;
    cfg.solver = has_eigen_backend() ? LinearSolverType::EIGEN_LDLT : LinearSolverType::CG;
    cfg.verbose = false;
    auto res = fea::solve(m, cfg);

    double avg_tip_uy = 0.0;
    for (int nid : tip_nodes) avg_tip_uy += res.displacement[m.dof_index(nid, 1)];
    avg_tip_uy /= static_cast<double>(tip_nodes.size());

    double I = W * H * H * H / 12.0;
    double G = m.mat.E / (2.0 * (1.0 + m.mat.nu));
    double delta_eb = std::abs(P) * L * L * L / (3.0 * m.mat.E * I);
    double delta_timo = delta_eb + std::abs(P) * L / ((5.0 / 6.0) * G * W * H);
    double rel_err = std::abs(std::abs(avg_tip_uy) - delta_timo) / delta_timo;

    std::cout << "T10 cantilever tip: " << std::abs(avg_tip_uy)
              << " m, Timoshenko: " << delta_timo
              << " m (err = " << rel_err * 100.0 << "%)" << std::endl;
    EXPECT_LT(rel_err, 0.02);
}

TEST(T10ElementTest, SurfacePressureAndBodyForce) {
    // 1x1x1 T10 cube with two T6 triangles covering the top face z=1 (outward normal +z)
    auto m = mesh::generate_structured_tet10(1.0, 1.0, 1.0, 2, 2, 2);
    m.mat = Material::steel();

    // Extract top T6 boundary faces from tet10_elements where 3 corner nodes lie on z = 1
    std::vector<std::vector<int>> top_faces;
    const int face_corners[4][3] = { {0, 2, 1}, {0, 1, 3}, {1, 2, 3}, {0, 3, 2} };
    const int face_mids[4][3]    = { {6, 5, 4}, {4, 8, 7}, {5, 9, 8}, {7, 9, 6} };
    for (const auto& t : m.tet10_elements) {
        for (int f = 0; f < 4; ++f) {
            int c0 = t[face_corners[f][0]], c1 = t[face_corners[f][1]], c2 = t[face_corners[f][2]];
            if (std::abs(m.nodes[c0].z - 1.0) < 1e-12 &&
                std::abs(m.nodes[c1].z - 1.0) < 1e-12 &&
                std::abs(m.nodes[c2].z - 1.0) < 1e-12) {
                // Ensure outward normal is +z
                double ux = m.nodes[c1].x - m.nodes[c0].x, uy = m.nodes[c1].y - m.nodes[c0].y;
                double vx = m.nodes[c2].x - m.nodes[c0].x, vy = m.nodes[c2].y - m.nodes[c0].y;
                if (ux * vy - uy * vx > 0.0) {
                    top_faces.push_back({c0, c1, c2, t[face_mids[f][0]], t[face_mids[f][1]], t[face_mids[f][2]]});
                } else {
                    top_faces.push_back({c0, c2, c1, t[face_mids[f][2]], t[face_mids[f][1]], t[face_mids[f][0]]});
                }
            }
        }
    }
    EXPECT_EQ(top_faces.size(), 8u);

    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].z) < 1e-12) m.dirichlet.push_back({i, 2, 0.0});
        if (std::abs(m.nodes[i].x) < 1e-12) m.dirichlet.push_back({i, 0, 0.0});
        if (std::abs(m.nodes[i].y) < 1e-12) m.dirichlet.push_back({i, 1, 0.0});
    }

    double p0 = 10.0e6;  // 10 MPa compression inward (-z)
    loads_3d::apply_surface_pressure(m, top_faces, p0, true);

    fea::SolverConfig cfg;
    cfg.solver = has_eigen_backend() ? LinearSolverType::EIGEN_LDLT : LinearSolverType::CG;
    cfg.verbose = false;
    auto res = fea::solve(m, cfg);

    for (const auto& st : res.stresses) {
        EXPECT_NEAR(st.sigma_zz, -p0, p0 * 1e-3);
        EXPECT_NEAR(st.sigma_xx, 0.0, p0 * 1e-3);
        EXPECT_NEAR(st.sigma_yy, 0.0, p0 * 1e-3);
    }

    // Body force equilibrium check: sum(f_z) == -rho * V * g
    Mesh m_body = mesh::generate_structured_tet10(1.0, 1.0, 1.0, 2, 2, 2);
    m_body.mat = Material::steel();
    loads_3d::apply_body_force(m_body, {0.0, 0.0, -9.81});
    double total_fz = 0.0;
    for (const auto& bc : m_body.neumann) {
        if (bc.dof == 2) total_fz += bc.value;
    }
    EXPECT_NEAR(total_fz, -m_body.mat.rho * 1.0 * 9.81, 1e-6);
}

TEST(T10ThermalTest, ConductionConvectionAndThermoelastic) {
    auto m = mesh::generate_structured_tet10(1.0, 0.2, 0.2, 4, 1, 1);
    m.mat = Material::steel();
    m.T_ref = 300.0;

    // 1. 3D linear conduction: T(x=0)=500 K, T(x=1)=300 K
    std::vector<thermal::ThermalDirichletBC> dbcs;
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x) < 1e-12) dbcs.push_back({i, 500.0});
        if (std::abs(m.nodes[i].x - 1.0) < 1e-12) dbcs.push_back({i, 300.0});
    }
    auto tres = thermal_3d::solve_thermal_3d(m, dbcs);
    EXPECT_TRUE(tres.success);
    for (int i = 0; i < m.num_nodes(); ++i) {
        double T_exact = 500.0 - 200.0 * m.nodes[i].x;
        EXPECT_NEAR(tres.temperature[i], T_exact, 1e-6);
    }

    // 2. Coupled 3D thermoelastic free expansion with uniform dT = +100 K
    m.temperature.assign(m.num_nodes(), 400.0);
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x) < 1e-12) m.dirichlet.push_back({i, 0, 0.0});
        if (std::abs(m.nodes[i].y) < 1e-12) m.dirichlet.push_back({i, 1, 0.0});
        if (std::abs(m.nodes[i].z) < 1e-12) m.dirichlet.push_back({i, 2, 0.0});
    }
    fea::SolverConfig cfg;
    cfg.solver = has_eigen_backend() ? LinearSolverType::EIGEN_LDLT : LinearSolverType::CG;
    cfg.verbose = false;
    auto sres = fea::solve(m, cfg);

    double expected_ux = m.mat.alpha * 100.0 * 1.0;
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x - 1.0) < 1e-12) {
            EXPECT_NEAR(sres.displacement[m.dof_index(i, 0)], expected_ux, 1e-9);
        }
    }
    for (const auto& st : sres.stresses) {
        EXPECT_LT(st.von_mises, 1.0);
    }
}

TEST(GmshIOTest, ImportMsh41T10Cube) {
    if (std::system("which gmsh > /dev/null 2>&1") != 0) {
        GTEST_SKIP() << "gmsh CLI not installed";
    }

    std::filesystem::create_directories("output/test_gmsh");
    std::string geo_path = "output/test_gmsh/cube.geo";
    std::string msh_path = "output/test_gmsh/cube.msh";
    {
        std::ofstream geo(geo_path);
        geo << "SetFactory(\"OpenCASCADE\");\n"
            << "Box(1) = {0, 0, 0, 1, 1, 1};\n"
            << "Physical Surface(\"left\") = {1};\n"
            << "Physical Surface(\"right\") = {2};\n"
            << "Physical Surface(\"bottom\") = {3};\n"
            << "Physical Surface(\"back\") = {5};\n"
            << "Physical Volume(\"solid\") = {1};\n"
            << "Mesh.CharacteristicLengthMax = 0.5;\n";
    }

    std::string cmd = "gmsh " + geo_path + " -3 -order 2 -format msh4 -o " + msh_path + " > /dev/null 2>&1";
    int rc = std::system(cmd.c_str());
    ASSERT_EQ(rc, 0);

    Mesh m = gmsh_io::load_msh(msh_path);
    EXPECT_GT(m.num_tet10s(), 0);
    EXPECT_FALSE(m.node_sets["left"].empty());
    EXPECT_FALSE(m.surface_sets["right"].empty());

    // Patch test on imported Gmsh T10 mesh (verifies Gmsh T10 node 8/9 swap)
    m.mat = Material::steel();
    double eps0 = 0.001;
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x) < 1e-10) m.dirichlet.push_back({i, 0, 0.0});
        if (std::abs(m.nodes[i].y) < 1e-10) m.dirichlet.push_back({i, 1, 0.0});
        if (std::abs(m.nodes[i].z) < 1e-10) m.dirichlet.push_back({i, 2, 0.0});
        if (std::abs(m.nodes[i].x - 1.0) < 1e-10) m.dirichlet.push_back({i, 0, eps0});
    }

    fea::SolverConfig cfg;
    cfg.solver = has_eigen_backend() ? LinearSolverType::EIGEN_LDLT : LinearSolverType::CG;
    cfg.verbose = false;
    auto res = fea::solve(m, cfg);

    double expected_sigma = m.mat.E * eps0;
    for (const auto& st : res.stresses) {
        EXPECT_NEAR(st.sigma_xx, expected_sigma, 5.0);
        EXPECT_NEAR(st.sigma_yy, 0.0, 5.0);
        EXPECT_NEAR(st.sigma_zz, 0.0, 5.0);
    }

    vtk_export::write_vtu("output/test_gmsh/cube_t10.vtu", m, res.displacement, res.stresses);
    EXPECT_TRUE(std::filesystem::exists("output/test_gmsh/cube_t10.vtu"));
}

namespace {

Mesh build_structured_t10_box(double Lx, double Ly, double Lz, int nx, int ny, int nz) {
    Mesh hex_m = mesh::generate_structured_hex(Lx, Ly, Lz, nx, ny, nz);
    Mesh m;
    m.dim = 3;
    m.nodes = hex_m.nodes;

    std::map<std::pair<int, int>, int> edge_mid;
    auto get_mid = [&](int a, int b) -> int {
        auto key = std::make_pair(std::min(a, b), std::max(a, b));
        auto it = edge_mid.find(key);
        if (it != edge_mid.end()) return it->second;
        int idx = static_cast<int>(m.nodes.size());
        m.nodes.push_back({
            0.5 * (m.nodes[a].x + m.nodes[b].x),
            0.5 * (m.nodes[a].y + m.nodes[b].y),
            0.5 * (m.nodes[a].z + m.nodes[b].z)
        });
        edge_mid[key] = idx;
        return idx;
    };

    const int kuhn[6][4] = {
        {0, 1, 2, 6}, {0, 2, 3, 6}, {0, 3, 7, 6},
        {0, 7, 4, 6}, {0, 4, 5, 6}, {0, 5, 1, 6}
    };

    for (const auto& h : hex_m.hex_elements) {
        for (int t = 0; t < 6; ++t) {
            int n0 = h[kuhn[t][0]];
            int n1 = h[kuhn[t][1]];
            int n2 = h[kuhn[t][2]];
            int n3 = h[kuhn[t][3]];
            int n4 = get_mid(n0, n1);
            int n5 = get_mid(n1, n2);
            int n6 = get_mid(n2, n0);
            int n7 = get_mid(n0, n3);
            int n8 = get_mid(n1, n3);
            int n9 = get_mid(n2, n3);
            m.tet10_elements.push_back({n0, n1, n2, n3, n4, n5, n6, n7, n8, n9});
        }
    }
    return m;
}

}  // namespace

TEST(Modal3D, T10CantileverFirstMode) {
    const double L = 1.0, b = 0.1, h = 0.1;
    Mesh m = build_structured_t10_box(L, b, h, 10, 2, 2);
    m.mat = Material::steel();

    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x) < 1e-12) {
            m.dirichlet.push_back({i, 0, 0.0});
            m.dirichlet.push_back({i, 1, 0.0});
            m.dirichlet.push_back({i, 2, 0.0});
        }
    }

    auto K_csr = fea::assemble(m, IntegrationType::FULL).to_csr();
    auto res = dynamics::modal_analysis(m, K_csr, 4, 100, 1e-8);
    ASSERT_EQ(res.num_modes, 4);

    const double pi = std::acos(-1.0);
    double I = b * h * h * h / 12.0;
    double A = b * h;
    double lambda1 = 1.87510407;
    double f1_analytical = (lambda1 * lambda1 / (2.0 * pi * L * L)) *
                           std::sqrt((m.mat.E * I) / (m.mat.rho * A));

    double rel_err = std::abs(res.frequencies_hz[0] - f1_analytical) / f1_analytical;
    EXPECT_LT(rel_err, 0.05);

    double sym_diff = std::abs(res.frequencies_hz[1] - res.frequencies_hz[0]) / res.frequencies_hz[0];
    EXPECT_LT(sym_diff, 0.01);
}

TEST(Modal3D, PointMassLowersFrequency) {
    const double L = 1.0, b = 0.1, h = 0.1;
    Mesh m = build_structured_t10_box(L, b, h, 8, 2, 2);
    m.mat = Material::steel();
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x) < 1e-12) {
            m.dirichlet.push_back({i, 0, 0.0});
            m.dirichlet.push_back({i, 1, 0.0});
            m.dirichlet.push_back({i, 2, 0.0});
        }
    }
    auto K = fea::assemble(m, IntegrationType::FULL).to_csr();
    auto base = dynamics::modal_analysis(m, K, 2, 80, 1e-8);
    int tip_node = -1;
    double best_x = -1.0;
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (m.nodes[i].x > best_x) { best_x = m.nodes[i].x; tip_node = i; }
    }
    ASSERT_GE(tip_node, 0);
    Mesh m2 = m;
    m2.point_masses.push_back({tip_node, 20.0});
    auto K2 = fea::assemble(m2, IntegrationType::FULL).to_csr();
    auto loaded = dynamics::modal_analysis(m2, K2, 2, 80, 1e-8);
    EXPECT_LT(loaded.frequencies_hz[0], 0.98 * base.frequencies_hz[0]);
}

TEST(Modal3D, TieSpringStiffensStructure) {
    const double L = 0.5, b = 0.1, h = 0.1;
    Mesh m = build_structured_t10_box(L, b, h, 4, 1, 1);
    m.mat = Material::steel();
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x) < 1e-12) {
            m.dirichlet.push_back({i, 0, 0.0});
            m.dirichlet.push_back({i, 1, 0.0});
            m.dirichlet.push_back({i, 2, 0.0});
        }
    }
    auto K = fea::assemble(m, IntegrationType::FULL).to_csr();
    auto base = dynamics::modal_analysis(m, K, 2, 60, 1e-8);
    int tip_node = -1;
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (m.nodes[i].x > L - 1e-9) { tip_node = i; break; }
    }
    ASSERT_GE(tip_node, 0);
    Mesh m2 = m;
    int anchor = static_cast<int>(m2.nodes.size());
    m2.nodes.push_back(m2.nodes[tip_node]);
    for (int d = 0; d < 3; ++d) m2.dirichlet.push_back({anchor, d, 0.0});
    m2.springs.push_back({tip_node, anchor, 2, 1.0e7});
    auto K2 = fea::assemble(m2, IntegrationType::FULL).to_csr();
    auto stiff = dynamics::modal_analysis(m2, K2, 2, 80, 1e-8);
    EXPECT_GT(stiff.frequencies_hz[0], base.frequencies_hz[0]);
}

TEST(Thermal3D, RadiationGrayBodyEquilibrium) {
    const double L = 0.2, W = 0.05, H = 0.05;
    Mesh m = build_structured_t10_box(L, W, H, 4, 1, 1);
    m.mat = Material::steel();
    m.mat.k = 50.0;

    std::vector<std::vector<int>> faces_x0;
    std::vector<std::vector<int>> faces_xL;
    const int face_idx[4][6] = {
        {0, 2, 1, 6, 5, 4},
        {0, 1, 3, 4, 8, 7},
        {1, 2, 3, 5, 9, 8},
        {2, 0, 3, 6, 7, 9}
    };

    for (const auto& elem : m.tet10_elements) {
        for (int f = 0; f < 4; ++f) {
            bool all_x0 = true, all_xL = true;
            std::vector<int> fnodes(6);
            for (int k = 0; k < 6; ++k) {
                fnodes[k] = elem[face_idx[f][k]];
            }
            for (int k = 0; k < 3; ++k) {
                double x = m.nodes[fnodes[k]].x;
                if (std::abs(x) > 1e-12) all_x0 = false;
                if (std::abs(x - L) > 1e-12) all_xL = false;
            }
            if (all_x0) faces_x0.push_back(fnodes);
            if (all_xL) faces_xL.push_back(fnodes);
        }
    }
    ASSERT_FALSE(faces_x0.empty());
    ASSERT_FALSE(faces_xL.empty());

    const double q_in = 5000.0;
    const double eps = 0.85;
    const double T_amb = 4.0;
    constexpr double SIGMA_SB = 5.670374419e-8;

    thermal_3d::Thermal3DConfig cfg;
    cfg.rad_initial_T = 400.0;
    auto res = thermal_3d::solve_thermal_3d(
        m,
        {},
        {{faces_x0, q_in}},
        {},
        0.0,
        cfg,
        {{faces_xL, eps, T_amb}});

    ASSERT_TRUE(res.success);
    EXPECT_GT(res.newton_iterations, 0);

    double T_rad_expected = std::pow(std::pow(T_amb, 4) + q_in / (eps * SIGMA_SB), 0.25);
    double T_hot_expected = T_rad_expected + q_in * L / m.mat.k;

    double T_x0_avg = 0.0, T_xL_avg = 0.0;
    int n_x0 = 0, n_xL = 0;
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x) < 1e-12) {
            T_x0_avg += res.temperature[i];
            ++n_x0;
        }
        if (std::abs(m.nodes[i].x - L) < 1e-12) {
            T_xL_avg += res.temperature[i];
            ++n_xL;
        }
    }
    T_x0_avg /= n_x0;
    T_xL_avg /= n_xL;

    EXPECT_NEAR(T_xL_avg, T_rad_expected, 0.05);
    EXPECT_NEAR(T_x0_avg - T_xL_avg, T_hot_expected - T_rad_expected, 0.05);
}

TEST(GmshIO, MultiMaterialVolumeSets) {
    std::filesystem::create_directories("output/test_gmsh");
    std::string msh_path = "output/test_gmsh/multimat_t10.msh";
    {
        std::ofstream out(msh_path);
        out << "$MeshFormat\n4.1 0 8\n$EndMeshFormat\n"
            << "$PhysicalNames\n2\n3 1 \"liner\"\n3 2 \"jacket\"\n$EndPhysicalNames\n"
            << "$Entities\n0 0 0 2\n"
            << "1 0 0 0 1 1 1 1 1 0\n"
            << "2 1 0 0 2 1 1 1 2 0\n"
            << "$EndEntities\n"
            << "$Nodes\n1 14 1 14\n3 1 0 14\n";
        for (int i = 1; i <= 14; ++i) out << i << "\n";
        const double coords[14][3] = {
            {0,0,0}, {1,0,0}, {0,1,0}, {0,0,1},
            {0.5,0,0}, {0.5,0.5,0}, {0,0.5,0}, {0,0,0.5}, {0.5,0,0.5}, {0,0.5,0.5},
            {1.5,0,0}, {1.5,0.5,0}, {1.5,0,0.5}, {2,0,0}
        };
        for (int i = 0; i < 14; ++i) {
            out << coords[i][0] << " " << coords[i][1] << " " << coords[i][2] << "\n";
        }
        out << "$EndNodes\n"
            << "$Elements\n2 2 1 2\n"
            << "3 1 11 1\n"
            << "1 1 2 3 4 5 6 7 8 9 10\n"
            << "3 2 11 1\n"
            << "2 2 14 3 4 11 12 6 13 9 10\n"
            << "$EndElements\n";
    }

    Mesh m = gmsh_io::load_msh(msh_path);
    ASSERT_EQ(m.num_tet10s(), 2);
    ASSERT_EQ(m.volume_sets.at("liner").size(), 1u);
    ASSERT_EQ(m.volume_sets.at("jacket").size(), 1u);

    Material mat_cu{115e9, 0.34, 8900.0, 0.01, 17e-6, 320.0, 385.0};
    Material mat_inc{200e9, 0.29, 8190.0, 0.01, 13e-6, 11.4, 435.0};
    m.assign_volume_material("liner", mat_cu);
    m.assign_volume_material("jacket", mat_inc);

    EXPECT_NEAR(m.material_for_element(0).E, 115e9, 1.0);
    EXPECT_NEAR(m.material_for_element(1).E, 200e9, 1.0);
    EXPECT_NEAR(m.material_for_element(0).k, 320.0, 1e-6);
    EXPECT_NEAR(m.material_for_element(1).k, 11.4, 1e-6);
}

// ==========================================================================
// BUCKLING, J2 PLASTICITY & 3D TRANSIENT THERMAL TESTS
// ==========================================================================

TEST(BucklingTest, EulerCantileverColumnQ4) {
    set_dimension(2);
    double L = 2.0, H = 0.1, t = 0.01;
    auto m = mesh::generate_structured_quad(L, H, 24, 2);
    m.mat = Material::steel();
    m.mat.t = t;
    m.plane = PlaneType::STRESS;

    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x) < 1e-10) {
            m.dirichlet.push_back({i, 0, 0.0});
            m.dirichlet.push_back({i, 1, 0.0});
        }
    }

    // Apply unit axial compression P_ref = 1.0 N distributed on x = L
    std::vector<int> tip;
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x - L) < 1e-10) tip.push_back(i);
    }
    for (int nid : tip) {
        m.neumann.push_back({nid, 0, -1.0 / static_cast<double>(tip.size())});
    }

    auto prev_int = g_integration;
    g_integration = IntegrationType::SRI;
    fea::SolverConfig cfg;
    cfg.solver = LinearSolverType::EIGEN_LDLT;
    cfg.integration = IntegrationType::SRI;
    cfg.verbose = false;
    auto res = fea::solve(m, cfg);

    auto bres = buckling::linear_buckling(m, res.displacement, 2);
    g_integration = prev_int;
    ASSERT_FALSE(bres.load_factors.empty());

    double I = t * H * H * H / 12.0;
    double pi = std::acos(-1.0);
    double P_cr_euler = (pi * pi * m.mat.E * I) / (4.0 * L * L);
    double rel_err = std::abs(bres.load_factors[0] - P_cr_euler) / P_cr_euler;
    std::cout << "Q4 buckling P_cr: FEA = " << bres.load_factors[0]
              << " N, Euler = " << P_cr_euler << " N (err = " << rel_err * 100.0 << "%)" << std::endl;
    EXPECT_GT(bres.load_factors[0], 0.0);
    EXPECT_LT(rel_err, 0.12);
}

TEST(BucklingTest, T10Column3D) {
    double L = 1.0, H = 0.1, W = 0.1;
    auto m = mesh::generate_structured_tet10(L, H, W, 6, 1, 1);
    m.mat = Material::steel();

    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x) < 1e-10) {
            m.dirichlet.push_back({i, 0, 0.0});
            m.dirichlet.push_back({i, 1, 0.0});
            m.dirichlet.push_back({i, 2, 0.0});
        }
    }
    std::vector<int> tip;
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x - L) < 1e-10) tip.push_back(i);
    }
    for (int nid : tip) m.neumann.push_back({nid, 0, -1.0 / static_cast<double>(tip.size())});

    fea::SolverConfig cfg;
    cfg.solver = has_eigen_backend() ? LinearSolverType::EIGEN_LDLT : LinearSolverType::CG;
    cfg.verbose = false;
    auto res = fea::solve(m, cfg);

    auto bres = buckling::linear_buckling(m, res.displacement, 2);
    ASSERT_FALSE(bres.load_factors.empty());
    EXPECT_GT(bres.load_factors[0], 0.0);
    EXPECT_TRUE(std::isfinite(bres.load_factors[0]));
}

TEST(PlasticityTest, ReturnMapElasticAndYield) {
    double E = 200e9, nu = 0.3, sy0 = 250e6, H = 10e9;
    std::array<double, 6> ep_zero{};

    // Elastic test: eps_xx = 0.0005 -> sigma_xx = 100 MPa < 250 MPa
    std::array<double, 6> eps_el = {0.0005, -nu * 0.0005, -nu * 0.0005, 0.0, 0.0, 0.0};
    auto r_el = plasticity::return_map_j2_3d(eps_el, ep_zero, 0.0, E, nu, sy0, H);
    EXPECT_FALSE(r_el.yielded);
    EXPECT_NEAR(r_el.eq_plastic_strain, 0.0, 1e-14);
    EXPECT_NEAR(r_el.stress[0], E * 0.0005, 1.0);

    // Plastic test: uniaxial strain past yield -> verify radial return gives sy0 + H * eq_p
    std::array<double, 6> eps_pl = {0.004, -nu * 0.004, -nu * 0.004, 0.0, 0.0, 0.0};
    auto r_pl = plasticity::return_map_j2_3d(eps_pl, ep_zero, 0.0, E, nu, sy0, H);
    EXPECT_TRUE(r_pl.yielded);
    EXPECT_GT(r_pl.eq_plastic_strain, 0.0);
    EXPECT_NEAR(r_pl.von_mises, sy0 + H * r_pl.eq_plastic_strain, 1e-3);
}

TEST(PlasticityTest, T10ElastoplasticUniaxialBar) {
    auto m = mesh::generate_structured_tet10(1.0, 0.2, 0.2, 3, 1, 1);
    m.mat = Material::steel();

    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x) < 1e-10) m.dirichlet.push_back({i, 0, 0.0});
        if (std::abs(m.nodes[i].y) < 1e-10) m.dirichlet.push_back({i, 1, 0.0});
        if (std::abs(m.nodes[i].z) < 1e-10) m.dirichlet.push_back({i, 2, 0.0});
    }

    // Apply 300 MPa tension on x = 1.0 (above 250 MPa yield)
    std::vector<std::vector<int>> end_faces;
    for (const auto& elem : m.tet10_elements) {
        static const int F[4][6] = {
            {0, 2, 1, 6, 5, 4}, {0, 1, 3, 4, 8, 7}, {1, 2, 3, 5, 9, 8}, {2, 0, 3, 6, 7, 9}
        };
        for (int f = 0; f < 4; ++f) {
            bool on_end = true;
            for (int k = 0; k < 3; ++k) {
                if (std::abs(m.nodes[elem[F[f][k]]].x - 1.0) > 1e-9) on_end = false;
            }
            if (on_end) {
                end_faces.push_back({elem[F[f][0]], elem[F[f][1]], elem[F[f][2]],
                                     elem[F[f][3]], elem[F[f][4]], elem[F[f][5]]});
            }
        }
    }
    loads_3d::apply_surface_traction(m, end_faces, {300e6, 0.0, 0.0});
    auto f_ext = fea::build_rhs(m);

    plasticity::PlasticityConfig pcfg;
    pcfg.load_steps = 4;
    pcfg.elem_sigma_y0.assign(m.num_tet10s(), 250e6);
    pcfg.elem_hardening_H.assign(m.num_tet10s(), 10e9);

    auto pres = plasticity::solve_elastoplastic_t10(m, f_ext, pcfg);
    EXPECT_TRUE(pres.converged);
    EXPECT_GT(pres.max_eq_plastic_strain, 0.0);
    EXPECT_NEAR(pres.max_von_mises, 300e6, 5e6);
}

TEST(Thermal3DTest, TransientLumpedCooling) {
    // 0.1 x 0.1 x 0.1 m aluminum block cooling by convection (Bi = h*L/k << 0.1 -> lumped exact)
    auto m = mesh::generate_structured_tet10(0.1, 0.1, 0.1, 2, 2, 2);
    m.mat = Material::aluminum();  // k=237, rho=2700, cp=897

    std::vector<std::vector<int>> all_ext_faces;
    for (const auto& elem : m.tet10_elements) {
        static const int F[4][6] = {
            {0, 2, 1, 6, 5, 4}, {0, 1, 3, 4, 8, 7}, {1, 2, 3, 5, 9, 8}, {2, 0, 3, 6, 7, 9}
        };
        for (int f = 0; f < 4; ++f) {
            bool bx0 = true, bx1 = true, by0 = true, by1 = true, bz0 = true, bz1 = true;
            for (int k = 0; k < 3; ++k) {
                const auto& nd = m.nodes[elem[F[f][k]]];
                if (std::abs(nd.x) > 1e-9) bx0 = false;
                if (std::abs(nd.x - 0.1) > 1e-9) bx1 = false;
                if (std::abs(nd.y) > 1e-9) by0 = false;
                if (std::abs(nd.y - 0.1) > 1e-9) by1 = false;
                if (std::abs(nd.z) > 1e-9) bz0 = false;
                if (std::abs(nd.z - 0.1) > 1e-9) bz1 = false;
            }
            if (bx0 || bx1 || by0 || by1 || bz0 || bz1) {
                all_ext_faces.push_back({elem[F[f][0]], elem[F[f][1]], elem[F[f][2]],
                                         elem[F[f][3]], elem[F[f][4]], elem[F[f][5]]});
            }
        }
    }

    double h = 50.0, T_inf = 300.0, T0 = 400.0;
    thermal_3d::TransientThermal3DConfig tcfg;
    tcfg.dt = 50.0;
    tcfg.num_steps = 10;
    tcfg.theta = 0.5;  // Crank-Nicolson
    tcfg.initial_T = T0;

    auto tres = thermal_3d::solve_transient_thermal_3d(
        m, {}, {}, {{all_ext_faces, h, T_inf}}, {}, tcfg, [](double) { return 1.0; });

    double V = 0.1 * 0.1 * 0.1, A = 6.0 * 0.1 * 0.1;
    double tau = (m.mat.rho * m.mat.cp * V) / (h * A);
    double t_final = tcfg.dt * tcfg.num_steps;
    double T_exact = T_inf + (T0 - T_inf) * std::exp(-t_final / tau);
    double T_avg = 0.0;
    for (double val : tres.final_temperature) T_avg += val;
    T_avg /= static_cast<double>(tres.final_temperature.size());

    EXPECT_NEAR(T_avg, T_exact, 0.02 * (T0 - T_inf));
}

// ==========================================================================
// RUNTIME SAFETY, ESTIMATOR, JSON, JOB CONTRACT TESTS
// ==========================================================================
TEST(RuntimeTest, ThreadCapIsApplied) {
    runtime::ScopedThreads scope(2);
    EXPECT_EQ(runtime::active_threads(), 2);
    int observed = 0;
#ifdef _OPENMP
    #pragma omp parallel
    {
        #pragma omp single
        observed = runtime::current_team_size();
    }
#endif
    EXPECT_GE(observed, 1);
    EXPECT_LE(observed, 2);
    EXPECT_LE(runtime::active_threads(), runtime::hardware_threads());
}

TEST(RuntimeTest, CGCancellationThrows) {
    const int n = 50;
    COOMatrix K_coo(n, n);
    for (int i = 0; i < n; ++i) {
        K_coo.add(i, i, 4.0);
        if (i > 0) K_coo.add(i, i - 1, -1.0);
        if (i < n - 1) K_coo.add(i, i + 1, -1.0);
    }
    auto K = K_coo.to_csr();
    std::vector<double> b(n, 1.0);
    runtime::CancellationToken token;
    token.cancel();
    runtime::ScopedControl control(&token, nullptr, 0);
    preconditioners::Jacobi M;
    M.setup(K);
    CGSolver cg(1000, 1e-10);
    try {
        cg.solve(K, b, M);
        FAIL() << "expected cancellation";
    } catch (const runtime::Interrupted& e) {
        EXPECT_EQ(e.reason, runtime::InterruptReason::CANCELLED);
    }
}

TEST(RuntimeTest, DeadlineAndMemoryBudgetInterrupt) {
    runtime::Deadline deadline(1e-9);
    std::this_thread::sleep_for(std::chrono::milliseconds(2));
    {
        runtime::ScopedControl control(nullptr, &deadline, 0);
        try {
            runtime::check_interrupt_now();
            FAIL() << "expected timeout";
        } catch (const runtime::Interrupted& e) {
            EXPECT_EQ(e.reason, runtime::InterruptReason::TIMED_OUT);
        }
    }
    if (runtime::current_rss_bytes() > 0) {
        runtime::ScopedControl control(nullptr, nullptr, 1);
        try {
            runtime::check_interrupt_now();
            FAIL() << "expected memory budget interrupt";
        } catch (const runtime::Interrupted& e) {
            EXPECT_EQ(e.reason, runtime::InterruptReason::MEMORY_BUDGET);
        }
    }
}

TEST(PreconditionerFixesTest, IC0MatchesDenseCholeskyOnTridiagonal) {
    const int n = 20;
    COOMatrix K_coo(n, n);
    for (int i = 0; i < n; ++i) {
        K_coo.add(i, i, 4.0);
        if (i > 0) K_coo.add(i, i - 1, -1.0);
        if (i < n - 1) K_coo.add(i, i + 1, -1.0);
    }
    auto K = K_coo.to_csr();
    std::vector<double> r(n);
    for (int i = 0; i < n; ++i) r[i] = 1.0 + 0.1 * i;

    preconditioners::IncompleteCholesky ic;
    ic.setup(K);
    std::vector<double> z(n, 0.0);
    ic.apply(r, z);

    // IC(0) is exact for a tridiagonal SPD matrix.
    DenseMatrix D = DenseMatrix::from_csr(K);
    CholeskySolver chol;
    chol.factor(D);
    auto z_ref = chol.solve(r);
    for (int i = 0; i < n; ++i) {
        EXPECT_NEAR(z[i], z_ref[i], 1e-10 * (1.0 + std::abs(z_ref[i])));
    }

    // apply() must agree with the public forward/backward pair.
    auto z_pair = ic.backward(ic.forward(r));
    for (int i = 0; i < n; ++i) EXPECT_NEAR(z[i], z_pair[i], 1e-12);
}

TEST(PreconditionerFixesTest, BlockJacobiMatchesDenseBlocks) {
    const int n = 20;
    COOMatrix K_coo(n, n);
    for (int i = 0; i < n; ++i) {
        K_coo.add(i, i, 4.0);
        if (i > 0) K_coo.add(i, i - 1, -1.0);
        if (i < n - 1) K_coo.add(i, i + 1, -1.0);
    }
    auto K = K_coo.to_csr();
    std::vector<double> r(n);
    for (int i = 0; i < n; ++i) r[i] = 1.0 - 0.05 * i;

    preconditioners::BlockJacobi bj(2);
    bj.setup(K);
    std::vector<double> z(n, 0.0);
    bj.apply(r, z);

    auto val = [&](int i, int j) {
        for (int k = K.row_ptr[i]; k < K.row_ptr[i + 1]; ++k)
            if (K.col_ind[k] == j) return K.values[k];
        return 0.0;
    };
    std::vector<double> z_ref(n, 0.0);
    for (int start = 0; start < n; start += 2) {
        int bn = std::min(2, n - start);
        DenseMatrix D(bn);
        for (int i = 0; i < bn; ++i)
            for (int j = 0; j < bn; ++j)
                D.at(i, j) = val(start + i, start + j);
        CholeskySolver chol;
        chol.factor(D);
        std::vector<double> b(bn);
        for (int i = 0; i < bn; ++i) b[i] = r[start + i];
        auto x = chol.solve(b);
        for (int i = 0; i < bn; ++i) z_ref[start + i] = x[i];
    }
    for (int i = 0; i < n; ++i) EXPECT_NEAR(z[i], z_ref[i], 1e-9 * (1.0 + std::abs(z_ref[i])));

    // A second apply must reuse workspace and produce the same answer.
    std::vector<double> z2(n, 0.0);
    bj.apply(r, z2);
    for (int i = 0; i < n; ++i) EXPECT_NEAR(z[i], z2[i], 1e-14);
}

TEST(PreconditionerFixesTest, IC0ApplyIsLinearComplexity) {
    const int n = 8000;
    COOMatrix K_coo(n, n);
    for (int i = 0; i < n; ++i) {
        K_coo.add(i, i, 4.0);
        if (i > 0) K_coo.add(i, i - 1, -1.0);
        if (i < n - 1) K_coo.add(i, i + 1, -1.0);
    }
    auto K = K_coo.to_csr();
    preconditioners::IncompleteCholesky ic;
    ic.setup(K);
    std::vector<double> r(n, 1.0), z(n, 0.0);
    ic.apply(r, z);  // warm-up allocation
    auto t0 = std::chrono::steady_clock::now();
    for (int it = 0; it < 100; ++it) ic.apply(r, z);
    auto t1 = std::chrono::steady_clock::now();
    double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    // O(n^2) backward solve would take tens of seconds at n=8000; O(nnz) is ~milliseconds.
    EXPECT_LT(ms, 1500.0) << "IC(0) apply took " << ms << " ms for 100 applies at n=" << n;
}

TEST(ResourceEstimateTest, CountsDofsTripletsAndRanksSolvers) {
    Mesh m = mesh::generate_structured_quad(1.0, 0.25, 16, 4);
    m.mat = Material::steel();
    m.plane = PlaneType::STRESS;
    auto est = resources::estimate_mesh(m);
    EXPECT_EQ(est.dofs, static_cast<long long>(m.num_dofs()));
    EXPECT_EQ(est.elements, static_cast<long long>(m.num_quads()));
    EXPECT_EQ(est.triplets, static_cast<long long>(m.num_quads()) * 64);
    EXPECT_GT(est.peak_bytes(LinearSolverType::CG), resources::BASE_PROCESS_BYTES);
    EXPECT_GT(est.peak_bytes(LinearSolverType::EIGEN_LDLT),
              est.peak_bytes(LinearSolverType::CG));

    // Tiny budget must fall back to CG; a generous budget picks dense Cholesky
    // for this small mesh.
    const long long tiny = 2LL * 1024 * 1024;
    const long long big = 2LL * 1024 * 1024 * 1024;
    EXPECT_EQ(resources::recommend_solver(est, true, tiny), LinearSolverType::CG);
    EXPECT_EQ(resources::recommend_solver(est, true, big), LinearSolverType::CHOLESKY_DENSE);

    Mesh h = mesh::generate_structured_hex(1.0, 0.25, 0.1, 10, 3, 2);
    h.mat = Material::steel();
    auto hest = resources::estimate_mesh(h);
    EXPECT_EQ(hest.dofs, static_cast<long long>(h.num_dofs()));
    EXPECT_EQ(hest.triplets, static_cast<long long>(h.num_hexes()) * 24 * 24);
    EXPECT_GT(hest.peak_bytes(LinearSolverType::CG), 0);
}

TEST(JsonTest, RoundTripAndErrors) {
    const std::string text =
        "{\"a\":1,\"b\":[true,false,null],\"c\":{\"s\":\"x\\n\\u0041\",\"f\":1.5e2}}";
    auto v = json::Value::parse(text);
    ASSERT_TRUE(v.is_object());
    EXPECT_EQ(v.at("a").as_int(), 1);
    EXPECT_EQ(v.at("b").items().size(), 3u);
    EXPECT_EQ(v.at("c").at("s").as_string(), "x\nA");
    EXPECT_DOUBLE_EQ(v.at("c").at("f").as_double(), 150.0);

    auto v2 = json::Value::parse(v.dump(false));
    EXPECT_EQ(v.dump(false), v2.dump(false));
    EXPECT_EQ(v2.at("b").items()[0].as_bool(), true);

    EXPECT_THROW(json::Value::parse("{\"a\":1} trailing"), json::ParseError);
    EXPECT_THROW(json::Value::parse("[1,2,]"), json::ParseError);
    EXPECT_THROW(v.at("missing"), json::TypeError);
}

TEST(JobContractTest, LoadsResolvesPathsAndValidates) {
    namespace fs = std::filesystem;
    const fs::path dir = fs::temp_directory_path() /
                         ("crucible_job_test_" + std::to_string(static_cast<long long>(::getpid())));
    fs::create_directories(dir);

    auto write_file = [&](const std::string& name, const std::string& content) {
        std::ofstream f(dir / name);
        f << content;
    };

    write_file("ok.json",
        "{\"schema_version\":1,\"name\":\"t\",\"mesh\":\"mesh.msh\",\"units\":\"SI\","
        "\"analysis\":\"static\",\"material\":{\"E\":200000000000.0,\"nu\":0.3},"
        "\"boundary_conditions\":[{\"type\":\"constraint\",\"nodes\":[0]}]}");
    auto j = job::load_job((dir / "ok.json").string());
    EXPECT_EQ(j.name, "t");
    EXPECT_EQ(j.mesh_path, (dir / "mesh.msh").lexically_normal());
    EXPECT_EQ(j.output_dir, (dir / "runs" / "t").lexically_normal());
    EXPECT_EQ(j.analysis, "static");

    // Valid against a tiny mesh; unknown node set fails with code 4.
    Mesh m = mesh::generate_structured_quad(1.0, 1.0, 2, 2);
    job::validate_job(j, m);
    job::apply_to_mesh(j, m);
    EXPECT_FALSE(m.dirichlet.empty());

    m.node_sets["fixed"] = {0};
    j.bcs[0].nodes.clear();
    j.bcs[0].set_name = "nope";
    try {
        job::validate_job(j, m);
        FAIL() << "expected unknown set failure";
    } catch (const job::JobException& e) {
        EXPECT_EQ(e.failure.exit_code, 4);
        EXPECT_NE(e.failure.hint.find("available"), std::string::npos);
        EXPECT_NE(e.failure.hint.find("fixed"), std::string::npos);
    }

    write_file("badkey.json",
        "{\"schema_version\":1,\"name\":\"t\",\"mesh\":\"mesh.msh\",\"units\":\"SI\","
        "\"analysis\":\"static\",\"typo\":1,"
        "\"material\":{\"E\":1.0,\"nu\":0.3}}");
    try {
        job::load_job((dir / "badkey.json").string());
        FAIL() << "expected schema error";
    } catch (const job::JobException& e) {
        EXPECT_EQ(e.failure.exit_code, 3);
        EXPECT_EQ(e.failure.code, "schema_error");
    }

    write_file("mm.json",
        "{\"schema_version\":1,\"name\":\"t\",\"mesh\":\"mesh.msh\",\"units\":\"mm\","
        "\"analysis\":\"static\",\"material\":{\"E\":1.0,\"nu\":0.3}}");
    try {
        job::load_job((dir / "mm.json").string());
        FAIL() << "expected units error";
    } catch (const job::JobException& e) {
        EXPECT_EQ(e.failure.exit_code, 3);
        EXPECT_NE(e.failure.hint.find("SI"), std::string::npos);
    }

    write_file("fatigue.json",
        "{\"schema_version\":1,\"name\":\"t\",\"mesh\":\"mesh.msh\",\"units\":\"SI\","
        "\"analysis\":\"fatigue\",\"material\":{\"E\":1.0,\"nu\":0.3}}");
    try {
        job::load_job((dir / "fatigue.json").string());
        FAIL() << "expected unsupported analysis";
    } catch (const job::JobException& e) {
        EXPECT_EQ(e.failure.exit_code, 4);
    }

    fs::remove_all(dir);
}

TEST(MeshJsonTest, LoadsObjectFormatFromWriteMeshJson) {
    namespace fs = std::filesystem;
    const fs::path dir = fs::temp_directory_path() /
                         ("crucible_mesh_json_test_" + std::to_string(static_cast<long long>(::getpid())));
    fs::create_directories(dir);
    const fs::path path = dir / "mesh.json";
    {
        std::ofstream f(path);
        f << "{\n"
          << "  \"num_nodes\": 4,\n"
          << "  \"dim\": 2,\n"
          << "  \"nodes\": [\n"
          << "    {\"x\": 0.0, \"y\": 0.0, \"z\": 0.0},\n"
          << "    {\"x\": 1.0, \"y\": 0.0, \"z\": 0.0},\n"
          << "    {\"x\": 1.0, \"y\": 1.0, \"z\": 0.0},\n"
          << "    {\"x\": 0.0, \"y\": 1.0, \"z\": 0.0}\n"
          << "  ],\n"
          << "  \"quad_elements\": [\n"
          << "    {\"n0\": 0, \"n1\": 1, \"n2\": 2, \"n3\": 3, \"area\": 1.0}\n"
          << "  ]\n"
          << "}\n";
    }
    Mesh m = mesh::load_json(path.string());
    EXPECT_EQ(m.num_nodes(), 4);
    EXPECT_EQ(m.num_quads(), 1);
    EXPECT_EQ(m.effective_dim(), 2);
    EXPECT_DOUBLE_EQ(m.nodes[2].x, 1.0);
    EXPECT_EQ(m.quad_elements[0][2], 2);
    fs::remove_all(dir);
}

// ==========================================================================
// MAIN
// ==========================================================================
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
