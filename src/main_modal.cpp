#include "fea.hpp"
#include "dynamics.hpp"
#include <iostream>
#include <fstream>
#include <filesystem>
#include <iomanip>
#include <cmath>

// ==========================================================================
// MODAL ANALYSIS -- Natural frequencies and mode shapes of a cantilever beam
// ==========================================================================

int main(int argc, char* argv[]) {
    int nx = 24;
    int ny = 2;
    if (argc > 1) nx = std::atoi(argv[1]);
    if (argc > 2) ny = std::atoi(argv[2]);

    set_dimension(2);
    g_nx = nx;
    g_ny = ny;
    g_integration = IntegrationType::SRI;

    double L = 1.0;
    double H = 0.05;
    double t = 0.01;

    std::cout << "=== CrucibleFEA: Cantilever Modal Analysis ===" << std::endl;
    std::cout << "Mesh: " << nx << "x" << ny << " Q4 (SRI)" << std::endl;

    auto m = mesh::generate_structured_quad(L, H, nx, ny);
    m.mat = Material::steel();
    m.mat.t = t;
    m.plane = PlaneType::STRESS;

    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x) < 1e-10) {
            m.dirichlet.push_back({i, 0, 0.0});
            m.dirichlet.push_back({i, 1, 0.0});
        }
    }

    auto K_coo = fea::assemble(m);
    auto K = K_coo.to_csr();

    int num_modes = 5;
    auto modal = dynamics::modal_analysis(m, K, num_modes, 100, 1e-8);

    // Euler-Bernoulli analytical bending frequencies for clamped-free beam
    double I = t * H * H * H / 12.0;
    double A = t * H;
    double pi = std::acos(-1.0);
    double betaL[3] = {1.87510407, 4.69409113, 7.85475744};
    double f_eb[3];
    for (int k = 0; k < 3; ++k) {
        f_eb[k] = (betaL[k] * betaL[k] / (2.0 * pi * L * L)) *
                  std::sqrt(m.mat.E * I / (m.mat.rho * A));
    }

    std::cout << "\n--- Analytical vs FEA Bending Frequencies ---" << std::endl;
    for (int k = 0; k < 3; ++k) {
        double err = std::abs(modal.frequencies_hz[k] - f_eb[k]) / f_eb[k] * 100.0;
        std::cout << "Mode " << (k + 1) << ": FEA = " << std::fixed << std::setprecision(2)
                  << modal.frequencies_hz[k] << " Hz, Euler-Bernoulli = " << f_eb[k]
                  << " Hz (error = " << err << "%)" << std::endl;
    }

    std::string outdir = "output/modal/simulations";
    std::filesystem::create_directories(outdir);

    postprocess::write_mesh_json(outdir + "/mesh.json", m);

    // Write modes.json
    {
        std::ofstream f(outdir + "/modes.json");
        f << "{\n  \"frequencies_hz\": [";
        for (int k = 0; k < modal.num_modes; ++k) {
            f << std::setprecision(6) << modal.frequencies_hz[k];
            if (k + 1 < modal.num_modes) f << ", ";
        }
        f << "],\n  \"analytical_eb_hz\": [" << f_eb[0] << ", " << f_eb[1] << ", " << f_eb[2] << "],\n";
        f << "  \"mode_shapes\": [\n";
        for (int k = 0; k < modal.num_modes; ++k) {
            f << "    [";
            for (size_t i = 0; i < modal.mode_shapes[k].size(); ++i) {
                f << std::setprecision(6) << modal.mode_shapes[k][i];
                if (i + 1 < modal.mode_shapes[k].size()) f << ", ";
            }
            f << "]" << (k + 1 < modal.num_modes ? "," : "") << "\n";
        }
        f << "  ]\n}\n";
    }

    // Write meta.json
    {
        std::ofstream f(outdir + "/meta.json");
        f << "{\n"
          << "  \"case\": \"modal\",\n"
          << "  \"nodes\": " << m.num_nodes() << ",\n"
          << "  \"elements\": " << m.num_quads() << ",\n"
          << "  \"dof\": " << m.num_dofs() << ",\n"
          << "  \"f1_hz\": " << std::setprecision(6) << modal.frequencies_hz[0] << ",\n"
          << "  \"f1_eb_hz\": " << f_eb[0] << ",\n"
          << "  \"f2_hz\": " << modal.frequencies_hz[1] << ",\n"
          << "  \"f2_eb_hz\": " << f_eb[1] << ",\n"
          << "  \"f3_hz\": " << modal.frequencies_hz[2] << ",\n"
          << "  \"f3_eb_hz\": " << f_eb[2] << "\n"
          << "}\n";
    }

    std::cout << "Output written to " << outdir << "/" << std::endl;
    return 0;
}
