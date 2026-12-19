#include "fea.hpp"
#include "nonlinear.hpp"
#include <iostream>
#include <fstream>
#include <filesystem>
#include <iomanip>
#include <cmath>

// ==========================================================================
// GEOMETRIC NONLINEARITY -- Large-deflection cantilever (Total Lagrangian)
// Compares linear elastic vs geometric nonlinear response (stress stiffening)
// ==========================================================================

int main(int argc, char* argv[]) {
    int nx = 20;
    int ny = 2;
    if (argc > 1) nx = std::atoi(argv[1]);
    if (argc > 2) ny = std::atoi(argv[2]);

    set_dimension(2);
    g_nx = nx;
    g_ny = ny;
    g_integration = IntegrationType::FULL;

    double L = 1.0;
    double H = 0.05;
    double t = 0.01;

    // Flexible polymer/elastomer beam so geometric nonlinearity is pronounced
    Material mat{1.0e7, 0.3, 1200.0, t, 0.0, 0.0, 0.0};
    double I = t * H * H * H / 12.0;
    // Choose P so linear tip deflection delta_lin = P*L^3/(3EI) ~ 0.30 m (30% of L)
    double P_max = -0.30 * 3.0 * mat.E * I / (L * L * L);

    std::cout << "=== CrucibleFEA: Geometric Nonlinearity (Cantilever) ===" << std::endl;
    std::cout << "Mesh: " << nx << "x" << ny << " Q4, P_max = " << P_max << " N" << std::endl;

    auto m = mesh::generate_structured_quad(L, H, nx, ny);
    m.mat = mat;
    m.plane = PlaneType::STRESS;

    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x) < 1e-10) {
            m.dirichlet.push_back({i, 0, 0.0});
            m.dirichlet.push_back({i, 1, 0.0});
        }
    }

    // Distribute tip load across right-edge nodes
    std::vector<int> tip_nodes;
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x - L) < 1e-10) {
            tip_nodes.push_back(i);
        }
    }
    int mid_tip = tip_nodes[tip_nodes.size() / 2];
    for (int nid : tip_nodes) {
        m.neumann.push_back({nid, 1, P_max / static_cast<double>(tip_nodes.size())});
    }

    // 1. Linear reference solve
    auto lin_res = fea::solve(m);
    double lin_uy = std::abs(lin_res.displacement[dof_index(mid_tip, 1)]);

    // 2. Nonlinear Total Lagrangian solve across load increments
    std::vector<double> f_ext(m.num_dofs(), 0.0);
    for (const auto& bc : m.neumann) {
        f_ext[dof_index(bc.node, bc.dof)] += bc.value;
    }

    const int n_curve = 6;
    std::vector<double> load_fracs, nl_tips_uy, nl_tips_ux, lin_tips_uy;

    nonlinear::NewtonRaphsonResult final_nl;
    for (int s = 1; s <= n_curve; ++s) {
        double frac = static_cast<double>(s) / n_curve;
        std::vector<double> f_step(m.num_dofs(), 0.0);
        for (size_t i = 0; i < f_ext.size(); ++i) f_step[i] = frac * f_ext[i];

        nonlinear::NewtonRaphsonConfig cfg;
        cfg.load_steps = 4;
        cfg.initial_load_fraction = 0.25;
        cfg.max_iterations = 30;
        cfg.relative_tolerance = 1e-6;
        cfg.line_search = false;

        auto res = nonlinear::newton_raphson(m, f_step, cfg);
        load_fracs.push_back(frac);
        nl_tips_ux.push_back(res.displacement[dof_index(mid_tip, 0)]);
        nl_tips_uy.push_back(std::abs(res.displacement[dof_index(mid_tip, 1)]));
        lin_tips_uy.push_back(frac * lin_uy);
        if (s == n_curve) final_nl = res;
    }

    double nl_uy = nl_tips_uy.back();
    double nl_ux = nl_tips_ux.back();
    std::cout << "\n--- Linear vs Nonlinear Tip Displacement ---" << std::endl;
    std::cout << "Linear |uy|:    " << lin_uy << " m (ux = 0 m)" << std::endl;
    std::cout << "Nonlinear |uy|: " << nl_uy << " m (ux = " << nl_ux << " m, foreshortening)" << std::endl;
    std::cout << "Converged: " << (final_nl.converged ? "YES" : "NO") << std::endl;

    auto nl_stresses = postprocess::compute_all_stresses(m, final_nl.displacement);
    double max_vm = 0.0;
    for (const auto& st : nl_stresses) max_vm = std::max(max_vm, st.von_mises);

    std::string outdir = "output/nonlinear/simulations";
    std::filesystem::create_directories(outdir);
    postprocess::write_mesh_json(outdir + "/mesh.json", m);
    postprocess::write_displacement_json(outdir + "/displacement.json", m, final_nl.displacement);
    postprocess::write_stress_json(outdir + "/stress.json", m, nl_stresses);
    postprocess::write_meta_json(outdir + "/meta.json", m, final_nl.displacement, nl_stresses,
                                 final_nl.iterations, 0.0);

    {
        std::ofstream f(outdir + "/load_displacement.json");
        f << "{\n  \"load_fraction\": [";
        for (size_t i = 0; i < load_fracs.size(); ++i) {
            f << load_fracs[i] << (i + 1 < load_fracs.size() ? ", " : "");
        }
        f << "],\n  \"linear_uy\": [";
        for (size_t i = 0; i < lin_tips_uy.size(); ++i) {
            f << lin_tips_uy[i] << (i + 1 < lin_tips_uy.size() ? ", " : "");
        }
        f << "],\n  \"nonlinear_uy\": [";
        for (size_t i = 0; i < nl_tips_uy.size(); ++i) {
            f << nl_tips_uy[i] << (i + 1 < nl_tips_uy.size() ? ", " : "");
        }
        f << "],\n  \"nonlinear_ux\": [";
        for (size_t i = 0; i < nl_tips_ux.size(); ++i) {
            f << nl_tips_ux[i] << (i + 1 < nl_tips_ux.size() ? ", " : "");
        }
        f << "],\n  \"p_max\": " << P_max << ",\n  \"max_von_mises\": " << max_vm << "\n}\n";
    }

    std::cout << "Output written to " << outdir << "/" << std::endl;
    return final_nl.converged ? 0 : 1;
}
