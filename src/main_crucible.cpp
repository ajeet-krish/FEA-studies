#include "fea.hpp"
#include "dynamics.hpp"
#include "thermal.hpp"
#include "gmsh_io.hpp"
#include "vtk_export.hpp"
#include <iostream>
#include <filesystem>
#include <string>
#include <vector>
#include <cmath>

// ==========================================================================
// CRUCIBLE CLI -- Unified driver for benchmarks and JSON/Gmsh jobs
// ==========================================================================

namespace {

void print_usage() {
    std::cout << "CrucibleFEA CLI\n"
              << "Usage:\n"
              << "  crucible list\n"
              << "  crucible bench <name> [options]\n"
              << "  crucible run <job.json>\n\n"
              << "Benchmarks:\n"
              << "  cantilever, cook, patch, plate_hole, cantilever_3d, modal, thermal_1d\n\n"
              << "Options:\n"
              << "  --solver auto|cholesky|eigen|cg   Linear solver backend\n"
              << "  --prec jacobi|ssor|ic0|block      CG preconditioner\n"
              << "  --bc elim|penalty                 Dirichlet BC enforcement\n"
              << "  --nx N                            Mesh resolution\n"
              << "  --q8                              Use Q8 elements (where supported)\n"
              << "  --vtk                             Export VTK .vtu file\n"
              << "  --out DIR                         Output directory\n";
}

LinearSolverType parse_solver(const std::string& s) {
    if (s == "cholesky") return LinearSolverType::CHOLESKY_DENSE;
    if (s == "eigen")    return LinearSolverType::EIGEN_LDLT;
    if (s == "cg")       return LinearSolverType::CG;
    return LinearSolverType::AUTO;
}

preconditioners::PreconditionerType parse_prec(const std::string& s) {
    if (s == "ssor")  return preconditioners::PreconditionerType::SSOR;
    if (s == "ic0")   return preconditioners::PreconditionerType::IC0;
    if (s == "block") return preconditioners::PreconditionerType::BLOCK_JACOBI;
    return preconditioners::PreconditionerType::JACOBI;
}

BCEnforcement parse_bc(const std::string& s) {
    if (s == "penalty") return BCEnforcement::PENALTY;
    return BCEnforcement::ELIMINATION;
}

std::string parse_json_string_field(const std::string& content, const std::string& key, const std::string& def = "") {
    std::string pattern = "\"" + key + "\"";
    size_t pos = content.find(pattern);
    if (pos == std::string::npos) return def;
    pos = content.find(':', pos + pattern.size());
    if (pos == std::string::npos) return def;
    ++pos;
    json::skip_ws(content, pos);
    if (pos >= content.size() || content[pos] != '"') return def;
    ++pos;
    size_t end = content.find('"', pos);
    if (end == std::string::npos) return def;
    return content.substr(pos, end - pos);
}

bool parse_json_bool_field(const std::string& content, const std::string& key, bool def = false) {
    std::string pattern = "\"" + key + "\"";
    size_t pos = content.find(pattern);
    if (pos == std::string::npos) return def;
    pos = content.find(':', pos + pattern.size());
    if (pos == std::string::npos) return def;
    ++pos;
    json::skip_ws(content, pos);
    if (content.compare(pos, 4, "true") == 0) return true;
    if (content.compare(pos, 5, "false") == 0) return false;
    return def;
}

int run_bench(int argc, char* argv[]) {
    if (argc < 3) {
        print_usage();
        return 1;
    }

    std::string name = argv[2];
    fea::SolverConfig cfg;
    int nx = 0;
    bool use_q8 = false;
    bool export_vtk = false;
    std::string outdir;

    for (int i = 3; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--solver" && i + 1 < argc) cfg.solver = parse_solver(argv[++i]);
        else if (arg == "--prec" && i + 1 < argc) cfg.prec = parse_prec(argv[++i]);
        else if (arg == "--bc" && i + 1 < argc) cfg.bc_mode = parse_bc(argv[++i]);
        else if (arg == "--nx" && i + 1 < argc) nx = std::atoi(argv[++i]);
        else if (arg == "--q8") use_q8 = true;
        else if (arg == "--vtk") export_vtk = true;
        else if (arg == "--out" && i + 1 < argc) outdir = argv[++i];
    }

    if (outdir.empty()) outdir = "output/cli_" + name;
    std::filesystem::create_directories(outdir);

    if (name == "cantilever") {
        int mx = (nx > 0) ? nx : 32;
        int my = std::max(2, mx / 4);
        double L = 1.0, H = 0.25, P = -1000.0;
        Mesh m = use_q8 ? mesh::generate_structured_quad8(L, H, mx, my)
                        : mesh::generate_structured_quad(L, H, mx, my);
        m.mat = Material::steel();
        m.plane = PlaneType::STRESS;
        for (int i = 0; i < m.num_nodes(); ++i) {
            if (std::abs(m.nodes[i].x) < 1e-10) {
                m.dirichlet.push_back({i, 0, 0.0});
                m.dirichlet.push_back({i, 1, 0.0});
            }
        }
        for (int i = 0; i < m.num_nodes(); ++i) {
            if (std::abs(m.nodes[i].x - L) < 1e-10 && std::abs(m.nodes[i].y - H) < 1e-10) {
                m.neumann.push_back({i, 1, P});
                break;
            }
        }
        auto res = fea::solve(m, cfg);
        postprocess::write_mesh_json(outdir + "/mesh.json", m);
        postprocess::write_displacement_json(outdir + "/displacement.json", m, res.displacement);
        postprocess::write_stress_json(outdir + "/stress.json", m, res.stresses);
        postprocess::write_meta_json(outdir + "/meta.json", m, res.displacement, res.stresses,
                                     res.cg_iterations, res.solve_time_ms);
        if (export_vtk) vtk_export::write_vtu(outdir + "/result.vtu", m, res.displacement, res.stresses);
        return 0;
    }

    if (name == "cook") {
        int mx = (nx > 0) ? nx : 16;
        Mesh m = mesh::generate_cook_quad8(48.0, 44.0, 60.0, mx, mx);
        m.mat = {1.0, 1.0 / 3.0, 1000.0, 1.0};
        m.plane = PlaneType::STRESS;
        for (int i = 0; i < m.num_nodes(); ++i) {
            if (std::abs(m.nodes[i].x) < 1e-10) {
                m.dirichlet.push_back({i, 0, 0.0});
                m.dirichlet.push_back({i, 1, 0.0});
            }
        }
        std::vector<int> right_nodes;
        for (int i = 0; i < m.num_nodes(); ++i) {
            if (std::abs(m.nodes[i].x - 48.0) < 1e-10) right_nodes.push_back(i);
        }
        for (size_t k = 0; k < right_nodes.size(); ++k) {
            double w = (k == 0 || k + 1 == right_nodes.size()) ? 0.5 / (right_nodes.size() - 1) : 1.0 / (right_nodes.size() - 1);
            m.neumann.push_back({right_nodes[k], 1, w});
        }
        auto res = fea::solve(m, cfg);
        postprocess::write_mesh_json(outdir + "/mesh.json", m);
        postprocess::write_displacement_json(outdir + "/displacement.json", m, res.displacement);
        postprocess::write_stress_json(outdir + "/stress.json", m, res.stresses);
        if (export_vtk) vtk_export::write_vtu(outdir + "/result.vtu", m, res.displacement, res.stresses);
        return 0;
    }

    if (name == "patch") {
        int mx = (nx > 0) ? nx : 4;
        Mesh m = mesh::generate_structured_quad(1.0, 1.0, mx, mx);
        m.mat = Material::steel();
        m.plane = PlaneType::STRESS;
        for (int i = 0; i < m.num_nodes(); ++i) {
            if (std::abs(m.nodes[i].x) < 1e-10) m.dirichlet.push_back({i, 0, 0.0});
            if (std::abs(m.nodes[i].y) < 1e-10) m.dirichlet.push_back({i, 1, 0.0});
            if (std::abs(m.nodes[i].x - 1.0) < 1e-10) m.dirichlet.push_back({i, 0, 0.001});
        }
        auto res = fea::solve(m, cfg);
        postprocess::write_mesh_json(outdir + "/mesh.json", m);
        postprocess::write_displacement_json(outdir + "/displacement.json", m, res.displacement);
        postprocess::write_stress_json(outdir + "/stress.json", m, res.stresses);
        if (export_vtk) vtk_export::write_vtu(outdir + "/result.vtu", m, res.displacement, res.stresses);
        return 0;
    }

    if (name == "plate_hole") {
        int mx = (nx > 0) ? nx : 16;
        Mesh m = mesh::generate_structured_quad(2.0, 2.0, mx, mx);
        // Remove elements inside quarter-circle hole r < 0.5 around (0,0)
        std::vector<std::array<int, 4>> kept;
        for (const auto& elem : m.quad_elements) {
            double cx = 0.0, cy = 0.0;
            for (int k = 0; k < 4; ++k) {
                cx += m.nodes[elem[k]].x * 0.25;
                cy += m.nodes[elem[k]].y * 0.25;
            }
            if (cx * cx + cy * cy >= 0.25) kept.push_back(elem);
        }
        m.quad_elements = std::move(kept);
        m.mat = Material::steel();
        m.plane = PlaneType::STRESS;
        for (int i = 0; i < m.num_nodes(); ++i) {
            if (std::abs(m.nodes[i].x) < 1e-10) m.dirichlet.push_back({i, 0, 0.0});
            if (std::abs(m.nodes[i].y) < 1e-10 && std::abs(m.nodes[i].x) < 1e-10) {
                m.dirichlet.push_back({i, 1, 0.0});
            }
            if (std::abs(m.nodes[i].x - 2.0) < 1e-10) {
                m.neumann.push_back({i, 0, 1e6 * 2.0 * m.mat.t / (mx + 1)});
            }
        }
        auto res = fea::solve(m, cfg);
        postprocess::write_mesh_json(outdir + "/mesh.json", m);
        postprocess::write_displacement_json(outdir + "/displacement.json", m, res.displacement);
        postprocess::write_stress_json(outdir + "/stress.json", m, res.stresses);
        if (export_vtk) vtk_export::write_vtu(outdir + "/result.vtu", m, res.displacement, res.stresses);
        return 0;
    }

    if (name == "cantilever_3d") {
        int mx = (nx > 0) ? nx : 16;
        double L = 1.0, H = 0.25, W = 0.1;
        Mesh m = mesh::generate_structured_hex(L, H, W, mx, 4, 2);
        m.dim = 3;
        m.mat = Material::steel();
        for (int i = 0; i < m.num_nodes(); ++i) {
            if (std::abs(m.nodes[i].x) < 1e-10) {
                m.dirichlet.push_back({i, 0, 0.0});
                m.dirichlet.push_back({i, 1, 0.0});
                m.dirichlet.push_back({i, 2, 0.0});
            }
        }
        std::vector<int> tip_nodes;
        for (int i = 0; i < m.num_nodes(); ++i) {
            if (std::abs(m.nodes[i].x - L) < 1e-10 && std::abs(m.nodes[i].y - H) < 1e-10) {
                tip_nodes.push_back(i);
            }
        }
        for (int nid : tip_nodes) {
            m.neumann.push_back({nid, 1, -1000.0 / static_cast<double>(tip_nodes.size())});
        }
        auto res = fea::solve(m, cfg);
        postprocess::write_mesh_json(outdir + "/mesh.json", m);
        postprocess::write_displacement_json(outdir + "/displacement.json", m, res.displacement);
        postprocess::write_stress_json(outdir + "/stress.json", m, res.stresses);
        if (export_vtk) vtk_export::write_vtu(outdir + "/result.vtu", m, res.displacement, res.stresses);
        return 0;
    }

    if (name == "modal") {
        int mx = (nx > 0) ? nx : 24;
        Mesh m = mesh::generate_structured_quad(1.0, 0.05, mx, 2);
        m.mat = Material::steel();
        m.mat.t = 0.01;
        m.plane = PlaneType::STRESS;
        for (int i = 0; i < m.num_nodes(); ++i) {
            if (std::abs(m.nodes[i].x) < 1e-10) {
                m.dirichlet.push_back({i, 0, 0.0});
                m.dirichlet.push_back({i, 1, 0.0});
            }
        }
        auto K = fea::assemble(m, IntegrationType::SRI).to_csr();
        auto modal = dynamics::modal_analysis(m, K, 5, 100, 1e-8);
        if (export_vtk && !modal.mode_shapes.empty()) {
            vtk_export::write_vtu(outdir + "/mode1.vtu", m, modal.mode_shapes[0]);
        }
        return 0;
    }

    if (name == "thermal_1d") {
        int mx = (nx > 0) ? nx : 32;
        Mesh m = mesh::generate_structured_quad(1.0, 0.1, mx, std::max(2, mx / 8));
        m.mat = Material::steel();
        std::vector<thermal::ThermalDirichletBC> dbcs;
        for (int i = 0; i < m.num_nodes(); ++i) {
            if (std::abs(m.nodes[i].x) < 1e-10) dbcs.push_back({i, 500.0});
            if (std::abs(m.nodes[i].x - 1.0) < 1e-10) dbcs.push_back({i, 300.0});
        }
        auto res = thermal::solve_thermal(m.nodes, m.quad_elements, m.mat, 0.01, dbcs, {}, {}, {});
        postprocess::write_mesh_json(outdir + "/mesh.json", m);
        postprocess::write_temperature_json(outdir + "/temperature.json", m.nodes, res.temperature);
        if (export_vtk) vtk_export::write_vtu(outdir + "/thermal.vtu", m, {}, {}, res.temperature);
        return res.success ? 0 : 1;
    }

    std::cerr << "Unknown benchmark: " << name << "\n";
    return 1;
}

int run_job(const std::string& job_path) {
    std::string content = json::read_file(job_path);
    std::string mesh_path = parse_json_string_field(content, "mesh");
    if (mesh_path.empty()) {
        throw std::runtime_error("Job JSON missing \"mesh\" path: " + job_path);
    }

    fea::SolverConfig cfg;
    cfg.solver = parse_solver(parse_json_string_field(content, "solver", "auto"));
    cfg.prec = parse_prec(parse_json_string_field(content, "prec", "jacobi"));
    cfg.bc_mode = parse_bc(parse_json_string_field(content, "bc", "elim"));
    bool export_vtk = parse_json_bool_field(content, "vtk", true);
    std::string outdir = parse_json_string_field(content, "output_dir", "output/cli_job");

    bool is_msh = (mesh_path.size() >= 4 &&
                   mesh_path.compare(mesh_path.size() - 4, 4, ".msh") == 0);
    Mesh m = is_msh ? gmsh_io::load_msh(mesh_path) : mesh::load_json(mesh_path);
    auto res = fea::solve(m, cfg);

    std::filesystem::create_directories(outdir);
    postprocess::write_mesh_json(outdir + "/mesh.json", m);
    postprocess::write_displacement_json(outdir + "/displacement.json", m, res.displacement);
    postprocess::write_stress_json(outdir + "/stress.json", m, res.stresses);
    postprocess::write_meta_json(outdir + "/meta.json", m, res.displacement, res.stresses,
                                 res.cg_iterations, res.solve_time_ms);
    if (export_vtk) {
        vtk_export::write_vtu(outdir + "/result.vtu", m, res.displacement, res.stresses);
    }
    std::cout << "Job output written to " << outdir << "/\n";
    return 0;
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc < 2 || std::string(argv[1]) == "--help" || std::string(argv[1]) == "-h") {
        print_usage();
        return 0;
    }

    std::string cmd = argv[1];
    if (cmd == "list") {
        std::cout << "Built-in benchmarks:\n"
                  << "  cantilever\n  cook\n  patch\n  plate_hole\n"
                  << "  cantilever_3d\n  modal\n  thermal_1d\n"
                  << "Eigen3 sparse direct backend: "
                  << (has_eigen_backend() ? "ENABLED" : "disabled") << "\n";
        return 0;
    }
    if (cmd == "bench") return run_bench(argc, argv);
    if (cmd == "run") {
        if (argc < 3) {
            std::cerr << "Missing <job.json>\n";
            return 1;
        }
        return run_job(argv[2]);
    }

    print_usage();
    return 1;
}
