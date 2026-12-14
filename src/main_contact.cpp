#include "fea.hpp"
#include "contact.hpp"
#include <iostream>
#include <fstream>
#include <filesystem>
#include <iomanip>
#include <cmath>

// ==========================================================================
// CONTACT MECHANICS -- Curved elastic block pressed onto rigid foundation
// Node-to-surface frictionless penalty contact with active-set iteration
// ==========================================================================

int main(int argc, char* argv[]) {
    int nx = 16;
    int ny = 8;
    if (argc > 1) nx = std::atoi(argv[1]);
    if (argc > 2) ny = std::atoi(argv[2]);

    set_dimension(2);
    g_nx = nx;
    g_ny = ny;
    g_integration = IntegrationType::FULL;

    double W = 1.0;
    double H = 0.5;
    double t = 0.01;

    std::cout << "=== CrucibleFEA: 2D Node-to-Surface Contact ===" << std::endl;
    std::cout << "Mesh: " << nx << "x" << ny << " Q4" << std::endl;

    auto m = mesh::generate_structured_quad(W, H, nx, ny);
    m.mat = Material::aluminum();
    m.mat.t = t;
    m.plane = PlaneType::STRAIN;

    // Slight parabolic crown on bottom face: y0(x) = 5e-4 * (x - W/2)^2
    // Center touches y=0, outer edges have small initial gap (~0.125 mm)
    for (auto& node : m.nodes) {
        double dx = node.x - 0.5 * W;
        double crown = 5.0e-4 * dx * dx * (1.0 - node.y / H);
        node.y += crown;
    }

    // Prevent rigid-body x-translation at top-center node
    int top_mid = ny * (nx + 1) + nx / 2;
    m.dirichlet.push_back({top_mid, 0, 0.0});

    // Apply uniform downward load on top face (total load = -50,000 N)
    double total_load = -50000.0;
    for (int i = 0; i <= nx; ++i) {
        int nid = ny * (nx + 1) + i;
        double w = (i == 0 || i == nx) ? 0.5 / nx : 1.0 / nx;
        m.neumann.push_back({nid, 1, total_load * w});
    }

    // Slave nodes: bottom edge of block
    std::vector<int> slave_nodes;
    for (int i = 0; i <= nx; ++i) {
        slave_nodes.push_back(i);
    }

    // Master rigid surface at y = 0
    std::vector<Node> aug_nodes = m.nodes;
    int m_left = static_cast<int>(aug_nodes.size());
    aug_nodes.push_back(Node{-0.5, 0.0, 0.0});
    int m_right = static_cast<int>(aug_nodes.size());
    aug_nodes.push_back(Node{W + 0.5, 0.0, 0.0});

    contact::ContactSurface master;
    master.add_segment(m_left, m_right);

    // Assemble base stiffness matrix
    auto K_base_coo = fea::assemble(m);
    double bc_penalty = fea::compute_penalty(K_base_coo);
    fea::apply_dirichlet_penalty(K_base_coo, m, bc_penalty);
    auto f_base = fea::build_rhs(m);
    fea::modify_rhs_dirichlet(f_base, m, bc_penalty);

    double contact_penalty = 1.0e11;  // N/m contact stiffness
    std::vector<double> u(m.num_dofs(), 0.0);

    // Initialize active set with nodes initially at y <= 1e-6
    std::vector<bool> is_active(slave_nodes.size(), false);
    for (size_t s = 0; s < slave_nodes.size(); ++s) {
        if (m.nodes[slave_nodes[s]].y <= 1e-6) is_active[s] = true;
    }

    // Active-set contact iteration
    int max_iters = 30;
    int iter_used = 0;
    for (int iter = 0; iter < max_iters; ++iter) {
        iter_used = iter + 1;

        COOMatrix K_coo = K_base_coo;
        std::vector<double> f_tot = f_base;

        int active_cnt = 0;
        for (size_t s = 0; s < slave_nodes.size(); ++s) {
            if (!is_active[s]) continue;
            ++active_cnt;
            int sn = slave_nodes[s];
            int dy = dof_index(sn, 1);
            double y0 = m.nodes[sn].y;
            // Enforce y0 + u_y >= 0 => u_y = -y0 with penalty
            K_coo.add(dy, dy, contact_penalty);
            f_tot[dy] += contact_penalty * (-y0);
        }

        auto K_csr = K_coo.to_csr();
        if (m.num_dofs() <= 1500) {
            CholeskySolver chol;
            chol.factor(DenseMatrix::from_csr(K_csr));
            u = chol.solve(f_tot);
        } else {
            CGSolver cg(10000, 1e-10);
            preconditioners::SSOR prec;
            prec.setup(K_csr);
            u = cg.solve(K_csr, f_tot, prec).x;
        }

        // Update active set: active if y_cur < 0 (penetration)
        std::vector<bool> next_active(slave_nodes.size(), false);
        bool changed = false;
        for (size_t s = 0; s < slave_nodes.size(); ++s) {
            int sn = slave_nodes[s];
            double y_cur = m.nodes[sn].y + u[dof_index(sn, 1)];
            next_active[s] = (y_cur <= 0.0);
            if (next_active[s] != is_active[s]) changed = true;
        }

        if (!changed && iter > 0) {
            std::cout << "Contact converged in " << iter_used << " iterations ("
                      << active_cnt << "/" << slave_nodes.size() << " active nodes)" << std::endl;
            break;
        }
        is_active = next_active;
    }

    // Compute contact reaction and penetration metrics
    double total_reaction = 0.0;
    double max_penetration = 0.0;
    int active_count = 0;
    for (size_t s = 0; s < slave_nodes.size(); ++s) {
        int sn = slave_nodes[s];
        double y_final = m.nodes[sn].y + u[dof_index(sn, 1)];
        if (y_final < 0.0) {
            ++active_count;
            max_penetration = std::max(max_penetration, -y_final);
            total_reaction += contact_penalty * (-y_final);
        }
    }

    double eq_err = std::abs(total_reaction - std::abs(total_load)) / std::abs(total_load) * 100.0;
    std::cout << "Active contact nodes: " << active_count << "/" << slave_nodes.size() << std::endl;
    std::cout << "Applied downward load: " << std::abs(total_load) << " N" << std::endl;
    std::cout << "Total contact reaction: " << total_reaction << " N (equilibrium error: "
              << eq_err << "%)" << std::endl;
    std::cout << "Max penetration: " << std::scientific << max_penetration << " m" << std::fixed << std::endl;

    auto stresses = postprocess::compute_all_stresses(m, u);

    std::string outdir = "output/contact/simulations";
    std::filesystem::create_directories(outdir);
    postprocess::write_mesh_json(outdir + "/mesh.json", m);
    postprocess::write_displacement_json(outdir + "/displacement.json", m, u);
    postprocess::write_stress_json(outdir + "/stress.json", m, stresses);
    postprocess::write_meta_json(outdir + "/meta.json", m, u, stresses, iter_used, 0.0);

    std::cout << "Output written to " << outdir << "/" << std::endl;
    return 0;
}
