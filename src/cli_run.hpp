#pragma once
#include "job.hpp"
#include "runtime.hpp"
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#ifndef _WIN32
#include <fcntl.h>
#include <sys/resource.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif
#endif

// ==========================================================================
// CLI COMMANDS -- inspect, validate, plan, run, result, capabilities, batch
// ==========================================================================

namespace cli {

namespace fs = std::filesystem;

struct CliOverrides {
    bool has_out = false;
    fs::path out_dir;
    bool overwrite = false;
    bool force_budget = false;
    bool has_profile = false;
    runtime::Profile profile = runtime::Profile::BALANCED;
    int threads = -1;       // -1 = not set
    int memory_mb = -1;
    double timeout_s = -1.0;
};

inline void apply_overrides(job::Job& j, const CliOverrides& o) {
    if (o.has_out) {
        fs::path p = fs::absolute(o.out_dir).lexically_normal();
        j.output_dir = p;
    }
    if (o.overwrite) j.overwrite = true;
    if (o.force_budget) j.force_budget = true;
    if (o.has_profile) j.profile = o.profile;
    if (o.threads >= 0) {
        if (o.threads < 1)
            job::fail(2, "usage_error", "--threads", "--threads must be at least 1");
        j.threads = o.threads;
    }
    if (o.memory_mb >= 0) {
        if (o.memory_mb < 64)
            job::fail(2, "usage_error", "--memory-mb", "--memory-mb must be at least 64");
        j.memory_budget_mb = o.memory_mb;
    }
    if (o.timeout_s >= 0.0) {
        if (o.timeout_s <= 0.0)
            job::fail(2, "usage_error", "--timeout-s", "--timeout-s must be positive");
        j.wall_timeout_s = o.timeout_s;
    }
}

inline void print_json(const json::Value& v, bool pretty) {
    std::cout << v.dump(pretty) << "\n";
}

struct CoutRedirect {
    std::ofstream file;
    std::streambuf* old_buf = nullptr;
    explicit CoutRedirect(const fs::path& p) : file(p) {
        if (file) old_buf = std::cout.rdbuf(file.rdbuf());
    }
    ~CoutRedirect() {
        if (old_buf) std::cout.rdbuf(old_buf);
        file.flush();
    }
};

inline void remove_all_quiet(const fs::path& p) {
    std::error_code ec;
    fs::remove_all(p, ec);
}

inline void publish_dir(const fs::path& temp, const fs::path& target, bool overwrite) {
    std::error_code ec;
    fs::create_directories(target.parent_path(), ec);
    if (fs::exists(target)) {
        if (!overwrite) {
            job::fail(7, "output_exists", "output_dir",
                      "output directory already exists: " + target.string(),
                      "choose a new output_dir, set overwrite true, or pass --overwrite");
        }
        fs::path backup = target.parent_path() /
                          ("." + target.filename().string() + ".old-" +
                           std::to_string(static_cast<long long>(getpid())));
        remove_all_quiet(backup);
        fs::rename(target, backup, ec);
        if (ec) {
            job::fail(7, "io_error", "output_dir",
                      "cannot replace existing output directory: " + ec.message());
        }
        fs::rename(temp, target, ec);
        if (ec) {
            std::error_code ec2;
            fs::rename(backup, target, ec2);
            job::fail(7, "io_error", "output_dir",
                      "cannot publish output directory: " + ec.message());
        }
        remove_all_quiet(backup);
    } else {
        fs::rename(temp, target, ec);
        if (ec) {
            job::fail(7, "io_error", "output_dir",
                      "cannot publish output directory: " + ec.message());
        }
    }
}

inline std::string temp_sibling(const fs::path& target, const char* tag) {
    return "." + target.filename().string() + "." + tag + "-" +
           std::to_string(static_cast<long long>(getpid()));
}

inline json::Value error_object(const job::JobFailure& f) {
    json::Value err = json::Value::object();
    err.set("code", json::Value::string(f.code));
    err.set("message", json::Value::string(f.message));
    if (!f.field.empty()) err.set("field", json::Value::string(f.field));
    if (!f.hint.empty()) err.set("hint", json::Value::string(f.hint));
    return err;
}

inline json::Value make_object(std::initializer_list<std::pair<const char*, json::Value>> items) {
    json::Value o = json::Value::object();
    for (const auto& kv : items) o.set(kv.first, kv.second);
    return o;
}

// ------------------------------------------------------------------
// capabilities / version
// ------------------------------------------------------------------
inline json::Value capabilities() {
    json::Value out = json::Value::object();
    out.set("name", json::Value::string("crucible"));
    out.set("version", json::Value::string(job::CLI_VERSION));
    out.set("schema_version", json::Value::number(job::SCHEMA_VERSION));

    json::Value commands = json::Value::array();
    for (const char* c : {"version", "capabilities", "inspect", "validate", "plan",
                          "run", "result", "batch", "list", "bench"})
        commands.push(json::Value::string(c));
    out.set("commands", std::move(commands));

    json::Value analyses = json::Value::array();
    for (const char* a : {"static", "modal", "thermal"}) analyses.push(json::Value::string(a));
    out.set("analyses", std::move(analyses));

    json::Value solvers = json::Value::array();
    for (const char* s : {"auto", "cholesky", "eigen", "cg"}) solvers.push(json::Value::string(s));
    out.set("solvers", std::move(solvers));

    json::Value precs = json::Value::array();
    for (const char* p : {"jacobi", "ssor", "ic0", "block"}) precs.push(json::Value::string(p));
    out.set("preconditioners", std::move(precs));

    json::Value profiles = json::Value::object();
    for (runtime::Profile pr : {runtime::Profile::ECO, runtime::Profile::BALANCED,
                                runtime::Profile::MAX}) {
        auto b = runtime::profile_budget(pr);
        json::Value pv = json::Value::object();
        pv.set("threads", json::Value::number(b.threads));
        pv.set("memory_mb", json::Value::number(b.memory_mb));
        pv.set("timeout_s", json::Value::number(b.wall_timeout_s));
        profiles.set(runtime::profile_name(pr), std::move(pv));
    }
    out.set("profiles", std::move(profiles));

    json::Value batch_def = json::Value::object();
    batch_def.set("threads", json::Value::number(runtime::profile_budget(runtime::Profile::BALANCED).threads));
    batch_def.set("memory_mb", json::Value::number(8192));
    out.set("batch_defaults", std::move(batch_def));

    json::Value mesh_formats = json::Value::object();
    mesh_formats.set(".msh", json::Value::string("Gmsh ASCII v4.x: T3 (2D), T4, H8, T10"));
    mesh_formats.set(".json", json::Value::string("2D quad mesh JSON (nodes, elements)"));
    out.set("mesh_formats", std::move(mesh_formats));
    out.set("units", json::Value::string("SI"));

    json::Value exits = json::Value::object();
    exits.set("0", json::Value::string("ok"));
    exits.set("1", json::Value::string("batch completed with one or more failed jobs"));
    exits.set("2", json::Value::string("usage_error"));
    exits.set("3", json::Value::string("schema_error"));
    exits.set("4", json::Value::string("validation_error"));
    exits.set("5", json::Value::string("resource_error (budget, timeout, cancelled)"));
    exits.set("6", json::Value::string("solver_error"));
    exits.set("7", json::Value::string("io_error"));
    out.set("exit_codes", std::move(exits));

    out.set("backends", make_object({
        {"eigen", json::Value::boolean(has_eigen_backend())},
        {"openmp", json::Value::boolean(runtime::active_threads() > 1)}
    }));
    out.set("hardware", make_object({
        {"threads", json::Value::number(runtime::hardware_threads())}
    }));
    out.set("docs", json::Value::string("docs/agent-usage.md"));
    json::Value schemas = json::Value::array();
    schemas.push(json::Value::string("schema/job-v1.schema.json"));
    schemas.push(json::Value::string("schema/result-v1.schema.json"));
    out.set("schemas", std::move(schemas));
    out.set("output_contract", json::Value::string(
        "runs/<name>/result.json plus field files; atomic directory publish; "
        "stdout is compact JSON, solver logs go to logs/solver.log"));
    return out;
}

// ------------------------------------------------------------------
// inspect / validate / plan
// ------------------------------------------------------------------
inline int inspect_command(const std::string& mesh_path, bool pretty) {
    try {
        print_json(job::inspect(mesh_path), pretty);
        return 0;
    } catch (const job::JobException& e) {
        print_json(job::error_json(e.failure), pretty);
        return e.failure.exit_code;
    } catch (const std::exception& e) {
        job::JobFailure f{"mesh_error", e.what(), "mesh", "", 4};
        print_json(job::error_json(f), pretty);
        return 4;
    }
}

inline int validate_command(const std::string& job_path, const CliOverrides& ov, bool pretty) {
    try {
        job::Job j = job::load_job(job_path);
        apply_overrides(j, ov);
        Mesh m = job::load_mesh(j);
        job::validate_job(j, m);
        json::Value out = json::Value::object();
        out.set("status", json::Value::string("ok"));
        out.set("valid", json::Value::boolean(true));
        out.set("schema_version", json::Value::number(job::SCHEMA_VERSION));
        out.set("name", json::Value::string(j.name));
        out.set("analysis", json::Value::string(j.analysis));
        out.set("mesh", job::mesh_info_json(m, &j));
        out.set("output_dir", json::Value::string(j.output_dir.string()));
        json::Value warnings = json::Value::array();
        for (const auto& w : j.warnings) warnings.push(json::Value::string(w));
        out.set("warnings", std::move(warnings));
        print_json(out, pretty);
        return 0;
    } catch (const job::JobException& e) {
        print_json(job::error_json(e.failure), pretty);
        return e.failure.exit_code;
    } catch (const std::exception& e) {
        job::JobFailure f{"validation_error", e.what(), "", "", 4};
        print_json(job::error_json(f), pretty);
        return 4;
    }
}

inline int plan_command(const std::string& job_path, const CliOverrides& ov, bool pretty) {
    try {
        job::Job j = job::load_job(job_path);
        apply_overrides(j, ov);
        Mesh m = job::load_mesh(j);
        job::validate_job(j, m);
        auto p = job::plan_job(j, m);
        print_json(job::plan_json(j, m, p), pretty);
        return 0;
    } catch (const job::JobException& e) {
        print_json(job::error_json(e.failure), pretty);
        return e.failure.exit_code;
    } catch (const std::exception& e) {
        job::JobFailure f{"validation_error", e.what(), "", "", 4};
        print_json(job::error_json(f), pretty);
        return 4;
    }
}

inline int result_command(const std::string& path, bool summary, bool pretty) {
    try {
        fs::path p(path);
        if (fs::is_directory(p)) p /= "result.json";
        if (!fs::exists(p)) {
            job::fail(7, "io_error", "result", "result file not found: " + p.string(),
                      "pass a run directory or path to result.json");
        }
        json::Value v = json::Value::parse_file(p.string());
        if (summary) {
            json::Value s = json::Value::object();
            for (const char* k : {"schema_version", "status", "name", "analysis", "results", "error"}) {
                const json::Value* f = v.find(k);
                if (f) s.set(k, *f);
            }
            print_json(s, pretty);
        } else {
            print_json(v, pretty);
        }
        return 0;
    } catch (const job::JobException& e) {
        print_json(job::error_json(e.failure), pretty);
        return e.failure.exit_code;
    } catch (const json::ParseError& e) {
        job::JobFailure f{"io_error", std::string("invalid result JSON: ") + e.what(), "result", "", 7};
        print_json(job::error_json(f), pretty);
        return 7;
    } catch (const std::exception& e) {
        job::JobFailure f{"io_error", e.what(), "result", "", 7};
        print_json(job::error_json(f), pretty);
        return 7;
    }
}

// ------------------------------------------------------------------
// run
// ------------------------------------------------------------------
inline double max_displacement(const Mesh& m, const std::vector<double>& u) {
    double max_d = 0.0;
    const int dim = m.effective_dim();
    for (int i = 0; i < m.num_nodes(); ++i) {
        double s = 0.0;
        for (int d = 0; d < dim; ++d) {
            double v = u[static_cast<size_t>(m.dof_index(i, d))];
            s += v * v;
        }
        max_d = std::max(max_d, std::sqrt(s));
    }
    return max_d;
}

inline int run_job_command(const std::string& job_path, const CliOverrides& ov, bool pretty) {
    using clock = std::chrono::steady_clock;
    const auto t_wall = clock::now();

    job::Job j;
    fs::path temp_dir;
    bool temp_created = false;

    auto wall_s = [&]() {
        return std::chrono::duration<double>(clock::now() - t_wall).count();
    };

    auto print_failure = [&](const job::JobFailure& f) {
        json::Value out = job::error_json(f);
        out.set("schema_version", json::Value::number(job::SCHEMA_VERSION));
        out.set("name", json::Value::string(j.name));
        out.set("analysis", json::Value::string(j.analysis));
        out.set("output_dir", json::Value::string(j.output_dir.string()));
        out.set("wall_time_s", json::Value::number(wall_s()));
        out.set("peak_rss_mb", json::Value::number(runtime::peak_rss_mb()));
        print_json(out, pretty);
        return f.exit_code;
    };

    auto publish_failure_result = [&](const job::JobFailure& f, const json::Value& solver_obj,
                                      const json::Value& results,
                                      const json::Value& resources) {
        if (!temp_created && temp_dir.empty()) return;
        if (!temp_created) return;
        // Remove partial field outputs, keep logs and result.json.
        std::error_code ec;
        for (const auto& entry : fs::directory_iterator(temp_dir, ec)) {
            const std::string nm = entry.path().filename().string();
            if (nm == "logs" || nm == "result.json") continue;
            fs::remove_all(entry.path(), ec);
        }
        json::Value out = json::Value::object();
        out.set("schema_version", json::Value::number(job::SCHEMA_VERSION));
        out.set("status", json::Value::string("error"));
        out.set("name", json::Value::string(j.name));
        out.set("analysis", json::Value::string(j.analysis));
        out.set("job", make_object({
            {"path", json::Value::string(j.path.string())},
            {"name", json::Value::string(j.name)}
        }));
        out.set("error", error_object(f));
        out.set("solver", solver_obj);
        out.set("results", results);
        out.set("resources", resources);
        out.set("output_dir", json::Value::string(j.output_dir.string()));
        out.set("outputs", json::Value::array());
        out.set("wall_time_s", json::Value::number(wall_s()));
        out.set("peak_rss_mb", json::Value::number(runtime::peak_rss_mb()));
        {
            std::ofstream rf(temp_dir / "result.json");
            rf << out.dump(true) << "\n";
        }
        std::error_code ec2;
        if (!(fs::exists(j.output_dir) && !j.overwrite)) {
            fs::rename(temp_dir, j.output_dir, ec2);
            if (ec2) remove_all_quiet(temp_dir);
        } else {
            remove_all_quiet(temp_dir);
        }
        temp_created = false;
    };

    try {
        j = job::load_job(job_path);
        apply_overrides(j, ov);

        Mesh m = job::load_mesh(j);
        job::validate_job(j, m);
        job::apply_to_mesh(j, m);
        job::ThermalBCs thermal_bcs;
        if (j.analysis == "thermal") thermal_bcs = job::resolve_thermal_bcs(j, m);

        job::Plan plan = job::plan_job(j, m);
        if (!plan.allowed) {
            job::fail(5, "resource_error", "resources.memory_mb", plan.explain,
                      "raise resources.memory_mb, choose solver cg, lower mesh size, "
                      "or set resources.force=true for an intentional over-budget run");
        }

        if (fs::exists(j.output_dir) && !j.overwrite) {
            job::fail(7, "output_exists", "output_dir",
                      "output directory already exists: " + j.output_dir.string(),
                      "choose a new output_dir, set overwrite true, or pass --overwrite");
        }

        std::error_code ec;
        fs::create_directories(j.output_dir.parent_path(), ec);
        temp_dir = j.output_dir.parent_path() / temp_sibling(j.output_dir, "tmp");
        remove_all_quiet(temp_dir);
        fs::create_directories(temp_dir / "logs", ec);
        if (ec) {
            job::fail(7, "io_error", "output_dir",
                      "cannot create temporary output directory: " + ec.message());
        }
        temp_created = true;

        // Solver output goes to logs, never stdout.
        {
            CoutRedirect redirect(temp_dir / "logs" / "solver.log");

            const long long budget_bytes =
                static_cast<long long>(plan.budget.memory_mb) * 1024LL * 1024LL;
            runtime::ScopedThreads thread_scope(plan.budget.threads);
            runtime::Deadline deadline(plan.budget.wall_timeout_s);
            runtime::ScopedControl control(nullptr, &deadline,
                                           j.force_budget ? 0LL : budget_bytes);

            json::Value solver_obj = json::Value::object();
            json::Value results = json::Value::object();
            json::Value resources = json::Value::object();
            resources.set("profile", json::Value::string(runtime::profile_name(plan.budget.profile)));
            resources.set("threads", json::Value::number(plan.budget.threads));
            resources.set("memory_budget_mb", json::Value::number(plan.budget.memory_mb));
            resources.set("timeout_s", json::Value::number(plan.budget.wall_timeout_s));
            resources.set("estimated_peak_mb", json::Value::number(plan.peak_bytes / (1024 * 1024)));
            resources.set("force", json::Value::boolean(plan.allowed && !plan.fits));

            json::Value outputs = json::Value::array();
            std::vector<std::string> output_names;
            auto add_output = [&](const std::string& name) { output_names.push_back(name); };

            bool failed = false;
            job::JobFailure failure;
            std::string solver_used = resources::solver_name(plan.solver);
            int iterations = 0;
            bool converged = true;

            try {
                if (j.analysis == "static") {
                    fea::SolverConfig cfg = job::solver_config_for(j);
                    cfg.verbose = false;
                    cfg.solver = plan.solver;
                    auto res = fea::solve(m, cfg);
                    solver_used = resources::solver_name(res.solver_used);
                    iterations = res.cg_iterations;
                    converged = (res.solver_used == LinearSolverType::CG) ? res.cg_converged : true;
                    if (res.solver_used == LinearSolverType::CG && !res.cg_converged) {
                        job::fail(6, "solver_error", "solver",
                                  "CG did not converge within " + std::to_string(j.cg_max_iter) +
                                      " iterations",
                                  "try preconditioner ssor/ic0/block, loosen cg_tol, "
                                  "increase cg_max_iter, or pick the eigen solver");
                    }
                    double max_disp = max_displacement(m, res.displacement);
                    double max_vm = 0.0;
                    for (const auto& s : res.stresses) max_vm = std::max(max_vm, s.von_mises);
                    results.set("max_displacement_m", json::Value::number(max_disp));
                    results.set("max_von_mises_pa", json::Value::number(max_vm));
                    results.set("element_stress_count", json::Value::number(static_cast<double>(res.stresses.size())));

                    solver_obj.set("requested", json::Value::string(resources::solver_name(j.solver)));
                    solver_obj.set("used", json::Value::string(solver_used));
                    solver_obj.set("preconditioner",
                                   json::Value::string(preconditioners::preconditioner_name(res.prec_used)));
                    solver_obj.set("iterations", json::Value::number(iterations));
                    solver_obj.set("converged", json::Value::boolean(converged));
                    solver_obj.set("solve_time_ms", json::Value::number(res.solve_time_ms));

                    postprocess::write_mesh_json((temp_dir / "mesh.json").string(), m);
                    add_output("mesh.json");
                    postprocess::write_displacement_json((temp_dir / "displacement.json").string(), m, res.displacement);
                    add_output("displacement.json");
                    postprocess::write_stress_json((temp_dir / "stress.json").string(), m, res.stresses);
                    add_output("stress.json");
                    postprocess::write_meta_json((temp_dir / "meta.json").string(), m, res.displacement,
                                                 res.stresses, res.cg_iterations, res.solve_time_ms);
                    add_output("meta.json");
                    if (j.vtk) {
                        vtk_export::write_vtu((temp_dir / "result.vtu").string(), m,
                                              res.displacement, res.stresses);
                        add_output("result.vtu");
                    }
                } else if (j.analysis == "modal") {
                    auto K_csr = fea::assemble(m, j.integration).to_csr();
                    auto modal = dynamics::modal_analysis(m, K_csr, j.modal_modes, 100, 1e-8);
                    solver_used = plan.has_eigen ? "eigen" : "cg";
                    iterations = 0;
                    converged = true;
                    double fmin = modal.frequencies_hz.empty() ? 0.0 : modal.frequencies_hz[0];
                    results.set("num_modes", json::Value::number(modal.num_modes));
                    results.set("min_frequency_hz", json::Value::number(fmin));
                    json::Value freqs = json::Value::array();
                    for (double f : modal.frequencies_hz) freqs.push(json::Value::number(f));
                    results.set("frequencies_hz", std::move(freqs));

                    solver_obj.set("requested", json::Value::string(resources::solver_name(j.solver)));
                    solver_obj.set("used", json::Value::string(solver_used));
                    solver_obj.set("preconditioner", json::Value::string("n/a (subspace iteration)"));
                    solver_obj.set("iterations", json::Value::number(0));
                    solver_obj.set("converged", json::Value::boolean(true));

                    postprocess::write_mesh_json((temp_dir / "mesh.json").string(), m);
                    add_output("mesh.json");
                    json::Value mj = json::Value::object();
                    mj.set("frequencies_hz", results.at("frequencies_hz"));
                    mj.set("num_modes", json::Value::number(modal.num_modes));
                    { std::ofstream mf(temp_dir / "modal.json"); mf << mj.dump(true) << "\n"; }
                    add_output("modal.json");
                    if (j.vtk && !modal.mode_shapes.empty()) {
                        vtk_export::write_vtu((temp_dir / "mode1.vtu").string(), m, modal.mode_shapes[0]);
                        add_output("mode1.vtu");
                    }
                } else if (j.analysis == "thermal") {
                    if (m.effective_dim() == 2) {
                        std::vector<double> heat_gen(static_cast<size_t>(m.num_quads()), j.heat_source);
                        bool use_cg = (plan.solver == LinearSolverType::CG);
                        auto res = thermal::solve_thermal(
                            m.nodes, m.quad_elements, m.mat, m.mat.t,
                            thermal_bcs.dirichlet, thermal_bcs.neumann_2d, {},
                            heat_gen, use_cg, j.cg_tol, j.cg_max_iter);
                        if (!res.success) {
                            job::fail(6, "solver_error", "solver",
                                      "thermal solve failed: " + res.error_message,
                                      "check temperature constraints and material k");
                        }
                        solver_used = use_cg ? "cg" : "cholesky";
                        iterations = res.cg_iterations;
                        converged = res.cg_converged;
                        double tmin = res.temperature.empty() ? 0.0 : res.temperature[0];
                        double tmax = tmin;
                        for (double T : res.temperature) {
                            tmin = std::min(tmin, T);
                            tmax = std::max(tmax, T);
                        }
                        results.set("min_temperature_k", json::Value::number(tmin));
                        results.set("max_temperature_k", json::Value::number(tmax));
                        solver_obj.set("requested", json::Value::string(resources::solver_name(j.solver)));
                        solver_obj.set("used", json::Value::string(solver_used));
                        solver_obj.set("preconditioner", json::Value::string("jacobi"));
                        solver_obj.set("iterations", json::Value::number(iterations));
                        solver_obj.set("converged", json::Value::boolean(converged));
                        solver_obj.set("solve_time_ms", json::Value::number(res.solve_time_ms));

                        postprocess::write_mesh_json((temp_dir / "mesh.json").string(), m);
                        add_output("mesh.json");
                        postprocess::write_temperature_json((temp_dir / "temperature.json").string(),
                                                            m.nodes, res.temperature);
                        add_output("temperature.json");
                        postprocess::write_heat_flux_json((temp_dir / "heat_flux.json").string(),
                                                          res.heat_flux_x, res.heat_flux_y);
                        add_output("heat_flux.json");
                        postprocess::write_thermal_meta_json(
                            (temp_dir / "meta.json").string(), m.num_nodes(), m.num_quads(),
                            m.mat.k, tmin, tmax, res.solve_time_ms, res.cg_iterations);
                        add_output("meta.json");
                        if (j.vtk) {
                            vtk_export::write_vtu((temp_dir / "result.vtu").string(), m, {}, {},
                                                  res.temperature);
                            add_output("result.vtu");
                        }
                    } else {
                        thermal_3d::Thermal3DConfig tcfg;
                        tcfg.solver = plan.solver;
                        tcfg.cg_max_iter = j.cg_max_iter;
                        tcfg.cg_tol = j.cg_tol;
                        tcfg.verbose = false;
                        auto res = thermal_3d::solve_thermal_3d(
                            m, thermal_bcs.dirichlet, thermal_bcs.flux_3d,
                            thermal_bcs.convection_3d, j.heat_source, tcfg);
                        if (!res.success) {
                            job::fail(6, "solver_error", "solver",
                                      "thermal 3D solve failed",
                                      "check temperature constraints and material k");
                        }
                        solver_used = resources::solver_name(plan.solver);
                        iterations = res.cg_iterations;
                        converged = true;
                        double tmin = res.temperature.empty() ? 0.0 : res.temperature[0];
                        double tmax = tmin;
                        for (double T : res.temperature) {
                            tmin = std::min(tmin, T);
                            tmax = std::max(tmax, T);
                        }
                        results.set("min_temperature_k", json::Value::number(tmin));
                        results.set("max_temperature_k", json::Value::number(tmax));
                        solver_obj.set("requested", json::Value::string(resources::solver_name(j.solver)));
                        solver_obj.set("used", json::Value::string(solver_used));
                        solver_obj.set("preconditioner", json::Value::string("ssor"));
                        solver_obj.set("iterations", json::Value::number(iterations));
                        solver_obj.set("converged", json::Value::boolean(converged));
                        solver_obj.set("solve_time_ms", json::Value::number(res.solve_time_ms));

                        postprocess::write_mesh_json((temp_dir / "mesh.json").string(), m);
                        add_output("mesh.json");
                        postprocess::write_temperature_json((temp_dir / "temperature.json").string(),
                                                            m.nodes, res.temperature);
                        add_output("temperature.json");
                        postprocess::write_thermal_meta_json(
                            (temp_dir / "meta.json").string(), m.num_nodes(), m.num_tet10s(),
                            m.mat.k, tmin, tmax, res.solve_time_ms, res.cg_iterations);
                        add_output("meta.json");
                        if (j.vtk) {
                            vtk_export::write_vtu((temp_dir / "result.vtu").string(), m, {}, {},
                                                  res.temperature);
                            add_output("result.vtu");
                        }
                    }
                }
            } catch (const runtime::Interrupted& e) {
                failed = true;
                failure.code = (e.reason == runtime::InterruptReason::MEMORY_BUDGET)
                                   ? "memory_budget_exceeded"
                                   : (e.reason == runtime::InterruptReason::TIMED_OUT
                                          ? "timeout"
                                          : "cancelled");
                failure.message = e.what();
                failure.field = "resources";
                failure.hint = (e.reason == runtime::InterruptReason::MEMORY_BUDGET)
                                   ? "lower mesh size, use solver cg, or raise resources.memory_mb"
                                   : "increase resources.timeout_s or reduce mesh size";
                failure.exit_code = 5;
            } catch (const job::JobException& e) {
                failed = true;
                failure = e.failure;
            } catch (const std::exception& e) {
                failed = true;
                failure.code = "solver_error";
                failure.message = e.what();
                failure.field = "solver";
                failure.hint = "check mesh quality, material values, constraints and loads";
                failure.exit_code = 6;
            }

            for (const auto& nm : output_names) outputs.push(json::Value::string(nm));

            if (!failed) {
                json::Value out = json::Value::object();
                out.set("schema_version", json::Value::number(job::SCHEMA_VERSION));
                out.set("status", json::Value::string("ok"));
                out.set("name", json::Value::string(j.name));
                out.set("analysis", json::Value::string(j.analysis));
                out.set("job", make_object({
                    {"path", json::Value::string(j.path.string())},
                    {"name", json::Value::string(j.name)}
                }));
                out.set("mesh", job::mesh_info_json(m, &j));
                out.set("solver", solver_obj);
                out.set("results", results);
                resources.set("peak_rss_mb", json::Value::number(runtime::peak_rss_mb()));
                resources.set("wall_time_s", json::Value::number(wall_s()));
                out.set("resources", resources);
                json::Value warnings = json::Value::array();
                for (const auto& w : j.warnings) warnings.push(json::Value::string(w));
                out.set("warnings", std::move(warnings));
                out.set("output_dir", json::Value::string(j.output_dir.string()));
                out.set("outputs", std::move(outputs));
                out.set("logs", json::Value::string("logs/solver.log"));
                {
                    std::ofstream rf(temp_dir / "result.json");
                    rf << out.dump(true) << "\n";
                }
            } else {
                // Write the failure manifest now; console output waits until the
                // redirect guard restores stdout.
                publish_failure_result(failure, solver_obj, results, resources);
                throw job::JobException(failure);
            }
        }
    } catch (const job::JobException& e) {
        if (temp_created) {
            // Publish an error result for failures after temp creation (e.g. solver exception).
            publish_failure_result(e.failure, json::Value::object(), json::Value::object(),
                                   json::Value::object());
        }
        return print_failure(e.failure);
    } catch (const std::exception& e) {
        job::JobFailure f{"internal_error", e.what(), "", "", 6};
        if (temp_created) {
            publish_failure_result(f, json::Value::object(), json::Value::object(),
                                   json::Value::object());
        }
        return print_failure(f);
    }

    // Success: publish result (temp_created still true on success path).
    try {
        if (temp_created) {
            publish_dir(temp_dir, j.output_dir, j.overwrite);
            temp_created = false;
        }
        std::ifstream rf(j.output_dir / "result.json");
        std::ostringstream ss;
        ss << rf.rdbuf();
        json::Value out = json::Value::parse(ss.str());
        print_json(out, pretty);
        return 0;
    } catch (const job::JobException& e) {
        return print_failure(e.failure);
    } catch (const std::exception& e) {
        job::JobFailure f{"io_error", e.what(), "output_dir", "", 7};
        return print_failure(f);
    }
}

// ------------------------------------------------------------------
// batch (POSIX process scheduler)
// ------------------------------------------------------------------
#ifndef _WIN32
inline volatile std::sig_atomic_t g_batch_interrupted = 0;

inline void batch_signal_handler(int) { g_batch_interrupted = 1; }

struct BatchJob {
    int index = 0;
    std::string name;
    fs::path job_path;
    fs::path output_dir;
    fs::path log_path;
    int threads = 1;
    int memory_budget_mb = 4096;
    long long est_mb = 0;
    double hard_timeout_s = 0.0;

    std::string state = "pending";  // pending, running, done
    std::string status;             // ok, error
    std::string code;
    std::string message;
    int exit_code = -1;
    double wall_s = 0.0;
    long long peak_rss_mb = 0;

    pid_t pid = -1;
    std::chrono::steady_clock::time_point start;
    std::chrono::steady_clock::time_point terminate_at;
    bool terminating = false;
    std::string kill_reason;
};

inline json::Value batch_event_finished(const BatchJob& j) {
    json::Value ev = json::Value::object();
    ev.set("event", json::Value::string("job_finished"));
    ev.set("index", json::Value::number(j.index));
    ev.set("name", json::Value::string(j.name));
    ev.set("status", json::Value::string(j.status));
    ev.set("exit_code", json::Value::number(j.exit_code));
    if (!j.code.empty()) ev.set("code", json::Value::string(j.code));
    if (!j.message.empty()) ev.set("message", json::Value::string(j.message));
    ev.set("wall_s", json::Value::number(j.wall_s));
    ev.set("peak_rss_mb", json::Value::number(j.peak_rss_mb));
    ev.set("output_dir", json::Value::string(j.output_dir.string()));
    return ev;
}

inline std::string code_for_exit(int code) {
    switch (code) {
        case 2: return "usage_error";
        case 3: return "schema_error";
        case 4: return "validation_error";
        case 5: return "resource_error";
        case 6: return "solver_error";
        case 7: return "io_error";
        default: return "job_failed";
    }
}

inline void extract_child_failure(const fs::path& log_path, std::string& message,
                                  std::string& code) {
    std::ifstream f(log_path, std::ios::binary);
    if (!f) return;
    std::ostringstream ss;
    ss << f.rdbuf();
    std::string content = ss.str();
    if (content.size() > 32768) content = content.substr(content.size() - 32768);
    // Find the last line that parses as an error JSON object.
    size_t pos = content.rfind("\n{");
    while (pos != std::string::npos) {
        size_t start = pos + 1;
        std::string line = content.substr(start);
        size_t nl = line.find('\n');
        while (nl != std::string::npos) {
            std::string candidate = line.substr(0, nl);
            if (!candidate.empty() && candidate.back() == '\r') candidate.pop_back();
            if (!candidate.empty() && candidate.front() == '{') {
                try {
                    json::Value v = json::Value::parse(candidate);
                    const json::Value* st = v.find("status");
                    const json::Value* err = v.find("error");
                    if (st && st->is_string() && st->as_string() == "error" && err && err->is_object()) {
                        if (const json::Value* m = err->find("message"))
                            if (m->is_string()) message = m->as_string();
                        if (const json::Value* c = err->find("code"))
                            if (c->is_string()) code = c->as_string();
                        return;
                    }
                } catch (...) {
                }
            }
            line = line.substr(nl + 1);
            nl = line.find('\n');
        }
        if (pos == 0) break;
        pos = content.rfind("\n{", pos - 1);
    }
}

inline std::string self_executable(const char* argv0) {
#ifdef __APPLE__
    uint32_t size = 0;
    _NSGetExecutablePath(nullptr, &size);
    std::vector<char> buf(size + 1, 0);
    if (_NSGetExecutablePath(buf.data(), &size) == 0) {
        std::error_code ec;
        fs::path p = fs::canonical(buf.data(), ec);
        return ec ? std::string(buf.data()) : p.string();
    }
#endif
    std::error_code ec;
    fs::path p = fs::absolute(argv0 ? argv0 : "crucible", ec);
    return p.string();
}

inline int batch_command(const std::string& manifest_path, const std::string& exe_path,
                         bool pretty) {
    using clock = std::chrono::steady_clock;
    std::vector<BatchJob> jobs;
    int total_threads = 0;
    int total_memory_mb = 0;
    double batch_hard_timeout = 0.0;
    fs::path temp_root;

    auto print_err = [&](const job::JobFailure& f) {
        json::Value out = job::error_json(f);
        out.set("schema_version", json::Value::number(job::SCHEMA_VERSION));
        print_json(out, pretty);
        return f.exit_code;
    };

    try {
        fs::path mpath = fs::absolute(manifest_path).lexically_normal();
        if (!fs::exists(mpath)) {
            job::fail(7, "io_error", "manifest", "manifest file not found: " + mpath.string());
        }
        json::Value root;
        try {
            root = json::Value::parse_file(mpath.string());
        } catch (const json::ParseError& e) {
            job::fail(3, "schema_error", "manifest", std::string("invalid JSON: ") + e.what());
        }
        if (!root.is_object())
            job::fail(3, "schema_error", "manifest", "manifest must be a JSON object");
        job::check_allowed(root, "manifest", {"schema_version", "resources", "jobs"});
        const long long sv = job::opt_int(root, "schema_version", "manifest", 0, true);
        if (sv != job::SCHEMA_VERSION)
            job::fail(3, "schema_error", "manifest.schema_version",
                      "unsupported schema_version " + std::to_string(sv),
                      "this CLI supports schema_version " + std::to_string(job::SCHEMA_VERSION));

        runtime::Profile profile = runtime::Profile::BALANCED;
        total_threads = runtime::profile_budget(profile).threads;
        total_memory_mb = 8192;
        if (const json::Value* res = root.find("resources")) {
            job::check_object(*res, "manifest.resources");
            job::check_allowed(*res, "manifest.resources",
                               {"profile", "threads", "memory_mb", "timeout_s"});
            const std::string p = job::opt_string(*res, "profile", "manifest.resources", "balanced");
            if (!runtime::parse_profile(p, profile))
                job::fail(3, "schema_error", "manifest.resources.profile",
                          "unknown profile '" + p + "'",
                          job::allowed_hint({"eco", "balanced", "max"}));
            auto pb = runtime::profile_budget(profile);
            total_threads = pb.threads;
            total_memory_mb = 8192;
            const long long th = job::opt_int(*res, "threads", "manifest.resources", total_threads);
            const long long mb = job::opt_int(*res, "memory_mb", "manifest.resources", total_memory_mb);
            const double to = job::opt_number(*res, "timeout_s", "manifest.resources", 0.0);
            if (th < 1 || th > 1024)
                job::fail(3, "schema_error", "manifest.resources.threads", "threads must be >= 1");
            if (mb < 64)
                job::fail(3, "schema_error", "manifest.resources.memory_mb", "memory_mb must be >= 64");
            if (to < 0.0)
                job::fail(3, "schema_error", "manifest.resources.timeout_s", "timeout_s must be >= 0");
            total_threads = static_cast<int>(th);
            total_memory_mb = static_cast<int>(mb);
            batch_hard_timeout = to;
        }

        const json::Value* jobs_v = root.find("jobs");
        if (!jobs_v || !jobs_v->is_array() || jobs_v->arr_val.empty())
            job::fail(3, "schema_error", "manifest.jobs",
                      "manifest.jobs must be a non-empty array");
        const fs::path mdir = mpath.parent_path();

        temp_root = fs::temp_directory_path() /
                    ("crucible-batch-" + std::to_string(static_cast<long long>(getpid())));
        remove_all_quiet(temp_root);
        std::error_code ec;
        fs::create_directories(temp_root, ec);

        std::set<std::string> used_outputs;
        for (size_t i = 0; i < jobs_v->arr_val.size(); ++i) {
            const std::string field = "manifest.jobs[" + std::to_string(i) + "]";
            const json::Value& entry = jobs_v->arr_val[i];
            job::check_object(entry, field);
            job::check_allowed(entry, field, {"job", "output_dir"});
            BatchJob bj;
            bj.index = static_cast<int>(i);
            bj.log_path = temp_root / ("job-" + std::to_string(i) + ".log");
            try {
                std::string job_arg = job::req_string(entry, "job", field);
                fs::path jp(job_arg);
                bj.job_path = (jp.is_absolute() ? jp : (mdir / jp)).lexically_normal();
                job::Job j = job::load_job(bj.job_path.string());
                CliOverrides ov;
                if (const json::Value* od = entry.find("output_dir")) {
                    if (!od->is_string())
                        job::fail(3, "schema_error", field + ".output_dir", "output_dir must be a string");
                    ov.has_out = true;
                    ov.out_dir = (fs::path(od->as_string()).is_absolute()
                                      ? fs::path(od->as_string())
                                      : (mdir / od->as_string()));
                }
                apply_overrides(j, ov);
                bj.name = j.name;
                bj.job_path = j.path;
                bj.output_dir = j.output_dir;

                Mesh m = job::load_mesh(j);
                job::validate_job(j, m);
                auto p = job::plan_job(j, m);
                bj.threads = p.budget.threads;
                bj.memory_budget_mb = p.budget.memory_mb;
                bj.est_mb = (p.peak_bytes + (1024 * 1024 - 1)) / (1024 * 1024);
                bj.hard_timeout_s = (batch_hard_timeout > 0.0)
                                        ? batch_hard_timeout
                                        : (p.budget.wall_timeout_s + 30.0);
                const std::string key = bj.output_dir.lexically_normal().string();
                if (used_outputs.count(key)) {
                    bj.state = "done";
                    bj.status = "error";
                    bj.code = "validation_error";
                    bj.message = "duplicate output_dir in batch: " + key;
                    bj.exit_code = 4;
                    bj.est_mb = 0;
                } else {
                    used_outputs.insert(key);
                    if (!p.allowed) {
                        bj.state = "done";
                        bj.status = "error";
                        bj.code = "resource_error";
                        bj.message = "job exceeds its own memory budget: " + p.explain;
                        bj.exit_code = 5;
                    } else if (bj.threads > total_threads) {
                        bj.state = "done";
                        bj.status = "error";
                        bj.code = "resource_error";
                        bj.message = "job needs " + std::to_string(bj.threads) +
                                     " threads but batch budget is " + std::to_string(total_threads);
                        bj.exit_code = 5;
                    } else if (bj.est_mb > total_memory_mb) {
                        bj.state = "done";
                        bj.status = "error";
                        bj.code = "resource_error";
                        bj.message = "estimated peak " + std::to_string(bj.est_mb) +
                                     " MB exceeds batch memory budget " +
                                     std::to_string(total_memory_mb) + " MB";
                        bj.exit_code = 5;
                    } else if (fs::exists(bj.output_dir) && !j.overwrite) {
                        bj.state = "done";
                        bj.status = "error";
                        bj.code = "output_exists";
                        bj.message = "output directory already exists: " + bj.output_dir.string();
                        bj.exit_code = 7;
                    }
                }
            } catch (const job::JobException& e) {
                bj.state = "done";
                bj.status = "error";
                bj.code = e.failure.code;
                bj.message = e.failure.message;
                bj.exit_code = e.failure.exit_code;
            } catch (const std::exception& e) {
                bj.state = "done";
                bj.status = "error";
                bj.code = "validation_error";
                bj.message = e.what();
                bj.exit_code = 4;
            }
            jobs.push_back(std::move(bj));
        }
    } catch (const job::JobException& e) {
        return print_err(e.failure);
    } catch (const std::exception& e) {
        job::JobFailure f{"validation_error", e.what(), "manifest", "", 4};
        return print_err(f);
    }

    // Emit preflight errors first and compute pending count.
    for (auto& bj : jobs) {
        if (bj.state == "done") print_json(batch_event_finished(bj), false);
    }
    bool any_preflight_pending = false;
    for (const auto& bj : jobs) if (bj.state == "pending") any_preflight_pending = true;
    if (!any_preflight_pending) {
        // emit summary below
    }

    int running_threads = 0;
    long long running_mem_mb = 0;
    std::vector<size_t> running;
    g_batch_interrupted = 0;
    std::signal(SIGINT, batch_signal_handler);
    std::signal(SIGTERM, batch_signal_handler);

    auto start_job = [&](BatchJob& bj) -> bool {
        std::vector<std::string> args;
        args.push_back(exe_path);
        args.push_back("run");
        args.push_back(bj.job_path.string());
        args.push_back("--out");
        args.push_back(bj.output_dir.string());
        std::vector<char*> argv;
        for (auto& s : args) argv.push_back(const_cast<char*>(s.c_str()));
        argv.push_back(nullptr);

        pid_t pid = fork();
        if (pid < 0) return false;
        if (pid == 0) {
            int fd = open(bj.log_path.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (fd >= 0) {
                dup2(fd, STDOUT_FILENO);
                dup2(fd, STDERR_FILENO);
                if (fd > 2) close(fd);
            }
            int devnull = open("/dev/null", O_RDONLY);
            if (devnull >= 0) {
                dup2(devnull, STDIN_FILENO);
                if (devnull > 2) close(devnull);
            }
            setpriority(PRIO_PROCESS, 0, 10);
            execv(exe_path.c_str(), argv.data());
            _exit(127);
        }
        bj.pid = pid;
        bj.state = "running";
        bj.start = clock::now();
        bj.terminating = false;
        bj.kill_reason.clear();
        running_threads += bj.threads;
        running_mem_mb += bj.est_mb;
        running.push_back(static_cast<size_t>(&bj - jobs.data()));

        json::Value ev = json::Value::object();
        ev.set("event", json::Value::string("job_started"));
        ev.set("index", json::Value::number(bj.index));
        ev.set("name", json::Value::string(bj.name));
        ev.set("pid", json::Value::number(bj.pid));
        ev.set("threads", json::Value::number(bj.threads));
        ev.set("estimated_mb", json::Value::number(bj.est_mb));
        print_json(ev, false);
        return true;
    };

    auto finish_job = [&](size_t idx, int status_code, int exit_code, const std::string& kill_reason) {
        BatchJob& bj = jobs[idx];
        bj.exit_code = exit_code;
        bj.wall_s = std::chrono::duration<double>(clock::now() - bj.start).count();
        if (!kill_reason.empty()) {
            bj.status = "error";
            bj.code = kill_reason;
            if (kill_reason == "memory_budget_exceeded") {
                bj.message = "terminated: RSS " + std::to_string(bj.peak_rss_mb) +
                             " MB exceeded per-job budget " +
                             std::to_string(bj.memory_budget_mb) + " MB";
            } else if (kill_reason == "timeout") {
                bj.message = "terminated: wall time exceeded " + std::to_string(bj.hard_timeout_s) + " s";
            } else {
                bj.message = "terminated: batch interrupted";
            }
            bj.exit_code = 5;
        } else if (WIFEXITED(status_code) && WEXITSTATUS(status_code) == 0) {
            bj.status = "ok";
        } else {
            bj.status = "error";
            if (WIFEXITED(status_code)) {
                bj.exit_code = WEXITSTATUS(status_code);
                bj.code = code_for_exit(bj.exit_code);
            } else if (WIFSIGNALED(status_code)) {
                bj.exit_code = 128 + WTERMSIG(status_code);
                bj.code = "crashed";
            }
            extract_child_failure(bj.log_path, bj.message, bj.code);
            if (bj.message.empty())
                bj.message = "child exited with code " + std::to_string(bj.exit_code);
        }
        running_threads -= bj.threads;
        running_mem_mb -= bj.est_mb;
        bj.state = "done";
        print_json(batch_event_finished(bj), false);
    };

    auto active = [&]() {
        int n = 0;
        for (const auto& bj : jobs) if (bj.state == "running") ++n;
        return n;
    };
    auto pending = [&]() {
        int n = 0;
        for (const auto& bj : jobs) if (bj.state == "pending") ++n;
        return n;
    };

    while (pending() > 0 || active() > 0) {
        if (g_batch_interrupted) {
            for (auto& bj : jobs) {
                if (bj.state == "running" && !bj.terminating) {
                    bj.terminating = true;
                    bj.kill_reason = "cancelled";
                    bj.terminate_at = clock::now();
                    kill(bj.pid, SIGTERM);
                }
            }
        } else {
            // Admit pending jobs whose resources fit alongside what is running.
            for (auto& bj : jobs) {
                if (bj.state != "pending") continue;
                if (running_threads + bj.threads > total_threads) continue;
                if (running_mem_mb + bj.est_mb > total_memory_mb) continue;
                if (!start_job(bj)) {
                    bj.state = "done";
                    bj.status = "error";
                    bj.code = "io_error";
                    bj.message = "fork failed";
                    bj.exit_code = 7;
                    print_json(batch_event_finished(bj), false);
                }
            }
        }

        // Poll running children.
        for (size_t idx = 0; idx < jobs.size(); ++idx) {
            BatchJob& bj = jobs[idx];
            if (bj.state != "running") continue;
            int st = 0;
            struct rusage ru;
            std::memset(&ru, 0, sizeof(ru));
            pid_t r = wait4(bj.pid, &st, WNOHANG, &ru);
            if (r == bj.pid) {
                long long child_peak = 0;
#ifdef __APPLE__
                child_peak = static_cast<long long>(ru.ru_maxrss) / (1024LL * 1024LL);
#else
                child_peak = static_cast<long long>(ru.ru_maxrss) / 1024LL;
#endif
                if (child_peak > bj.peak_rss_mb) bj.peak_rss_mb = child_peak;
                finish_job(idx, st, WEXITSTATUS(st), bj.kill_reason);
                continue;
            }
            if (r < 0 && errno != EINTR) {
                bj.status = "error";
                bj.code = "io_error";
                bj.message = "waitpid failed for child";
                finish_job(idx, 0, 7, bj.kill_reason);
                continue;
            }

            const auto now = clock::now();
            const double elapsed = std::chrono::duration<double>(now - bj.start).count();
            const long long rss = runtime::process_rss_mb(bj.pid);
            if (rss > bj.peak_rss_mb) bj.peak_rss_mb = rss;

            if (!bj.terminating) {
                if (g_batch_interrupted) {
                    bj.terminating = true;
                    bj.kill_reason = "cancelled";
                    bj.terminate_at = now;
                    kill(bj.pid, SIGTERM);
                } else if (rss > bj.memory_budget_mb) {
                    bj.terminating = true;
                    bj.kill_reason = "memory_budget_exceeded";
                    bj.terminate_at = now;
                    kill(bj.pid, SIGTERM);
                } else if (bj.hard_timeout_s > 0.0 && elapsed > bj.hard_timeout_s) {
                    bj.terminating = true;
                    bj.kill_reason = "timeout";
                    bj.terminate_at = now;
                    kill(bj.pid, SIGTERM);
                }
            } else {
                const double waited =
                    std::chrono::duration<double>(now - bj.terminate_at).count();
                if (waited > 0.5) {
                    kill(bj.pid, SIGKILL);
                }
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    remove_all_quiet(temp_root);

    int ok_count = 0, failed_count = 0;
    for (const auto& bj : jobs) {
        if (bj.status == "ok") ++ok_count;
        else ++failed_count;
    }
    json::Value summary = json::Value::object();
    summary.set("event", json::Value::string("batch_finished"));
    summary.set("schema_version", json::Value::number(job::SCHEMA_VERSION));
    summary.set("status", json::Value::string(failed_count == 0 ? "ok" : "error"));
    summary.set("total", json::Value::number(static_cast<double>(jobs.size())));
    summary.set("ok", json::Value::number(ok_count));
    summary.set("failed", json::Value::number(failed_count));
    json::Value res = json::Value::object();
    res.set("threads", json::Value::number(total_threads));
    res.set("memory_mb", json::Value::number(total_memory_mb));
    summary.set("resources", std::move(res));
    json::Value arr = json::Value::array();
    for (const auto& bj : jobs) {
        json::Value o = json::Value::object();
        o.set("index", json::Value::number(bj.index));
        o.set("name", json::Value::string(bj.name));
        o.set("status", json::Value::string(bj.status.empty() ? "error" : bj.status));
        o.set("exit_code", json::Value::number(bj.exit_code));
        if (!bj.code.empty()) o.set("code", json::Value::string(bj.code));
        if (!bj.message.empty()) o.set("message", json::Value::string(bj.message));
        o.set("wall_s", json::Value::number(bj.wall_s));
        o.set("peak_rss_mb", json::Value::number(bj.peak_rss_mb));
        o.set("output_dir", json::Value::string(bj.output_dir.string()));
        arr.push(std::move(o));
    }
    summary.set("jobs", std::move(arr));
    print_json(summary, pretty);
    if (g_batch_interrupted) return 130;
    return failed_count == 0 ? 0 : 1;
}
#endif

}  // namespace cli
