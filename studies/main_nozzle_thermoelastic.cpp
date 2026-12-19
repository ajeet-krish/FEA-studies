#include "fea.hpp"
#include "gmsh_io.hpp"
#include "loads_3d.hpp"
#include "thermal_3d.hpp"
#include "vtk_export.hpp"
#include <iostream>
#include <fstream>
#include <filesystem>
#include <iomanip>
#include <cmath>

// ==========================================================================
// 3D ROCKET CHAMBER / NOZZLE WALL -- Coupled 3D T10 Thermoelastic Analysis
// Material: Inconel 718 (E = 205 GPa, nu = 0.29, alpha = 13e-6 /K, k = 11.4 W/mK)
// Geometry: Quarter-symmetry cylinder (a = 0.050 m, b = 0.062 m, L = 0.060 m)
// Loads: T_inner = 900 K, T_outer = 350 K, internal pressure p_i = 10 MPa
// Analytical validation: Logarithmic radial T(r) + Lame + Timoshenko-Goodier
// ==========================================================================

int main(int argc, char* argv[]) {
    std::string msh_path = (argc > 1) ? argv[1] : "cad/nozzle_section.msh";
    std::cout << "=== CrucibleFEA: 3D Rocket Chamber Thermoelastic (T10) ===" << std::endl;

    Mesh m = gmsh_io::load_msh(msh_path);
    // Inconel 718
    m.mat = { 205.0e9, 0.29, 8190.0, 0.01, 13.0e-6, 11.4, 435.0 };
    m.T_ref = 350.0;

    const double a = 0.050;
    const double b = 0.062;
    const double L = 0.060;
    const double T_i = 900.0;
    const double T_o = 350.0;
    const double p_i = 10.0e6;

    std::cout << "Loaded Gmsh T10 mesh: " << m.num_nodes() << " nodes, "
              << m.num_tet10s() << " T10 elements, " << m.num_dofs() << " DOFs" << std::endl;

    // ------------------------------------------------------------------
    // Step 1: 3D T10 Steady-State Thermal Solve
    // ------------------------------------------------------------------
    std::vector<thermal::ThermalDirichletBC> t_bcs;
    for (int i = 0; i < m.num_nodes(); ++i) {
        double r = std::hypot(m.nodes[i].x, m.nodes[i].y);
        if (std::abs(r - a) < 1e-4) t_bcs.push_back({i, T_i});
        else if (std::abs(r - b) < 1e-4) t_bcs.push_back({i, T_o});
    }

    auto tres = thermal_3d::solve_thermal_3d(m, t_bcs);
    if (!tres.success) {
        std::cerr << "Thermal 3D solve failed\n";
        return 1;
    }
    m.temperature = tres.temperature;

    double max_T_err_pct = 0.0;
    for (int i = 0; i < m.num_nodes(); ++i) {
        double r = std::hypot(m.nodes[i].x, m.nodes[i].y);
        double T_ana = T_o + (T_i - T_o) * std::log(b / r) / std::log(b / a);
        double err = std::abs(m.temperature[i] - T_ana) / (T_i - T_o) * 100.0;
        max_T_err_pct = std::max(max_T_err_pct, err);
    }
    std::cout << "3D Thermal solve time: " << tres.solve_time_ms
              << " ms, Max radial T error: " << max_T_err_pct << "%" << std::endl;

    // ------------------------------------------------------------------
    // Step 2: 3D T10 Coupled Thermoelastic Solve (Plane Strain Symmetry)
    // ------------------------------------------------------------------
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (std::abs(m.nodes[i].x) < 1e-5) m.dirichlet.push_back({i, 0, 0.0});
        if (std::abs(m.nodes[i].y) < 1e-5) m.dirichlet.push_back({i, 1, 0.0});
        if (std::abs(m.nodes[i].z) < 1e-5 || std::abs(m.nodes[i].z - L) < 1e-5) {
            m.dirichlet.push_back({i, 2, 0.0});
        }
    }

    // Internal chamber pressure on inner_wall faces oriented radially outward (+r)
    const auto& inner_faces = m.surface_sets.at("inner_wall");
    std::vector<std::vector<int>> outward_faces, inward_faces;
    for (const auto& face : inner_faces) {
        Node pos;
        std::array<double, 3> n_hat;
        double j_area = 0.0;
        std::vector<double> N;
        loads_3d::eval_face_geometry(m, face, 1.0 / 3.0, 1.0 / 3.0, N, pos, n_hat, j_area);
        double dot_rad = n_hat[0] * pos.x + n_hat[1] * pos.y;
        if (dot_rad >= 0.0) outward_faces.push_back(face);
        else inward_faces.push_back(face);
    }
    loads_3d::apply_surface_pressure(m, outward_faces, p_i, false);
    loads_3d::apply_surface_pressure(m, inward_faces, p_i, true);

    fea::SolverConfig cfg;
    cfg.solver = has_eigen_backend() ? LinearSolverType::EIGEN_LDLT : LinearSolverType::CG;
    cfg.bc_mode = BCEnforcement::ELIMINATION;
    cfg.verbose = true;
    auto sres = fea::solve(m, cfg);

    // Analytical Lame + Timoshenko-Goodier thermoelastic plane-strain thick cylinder:
    // Hoop stress sigma_theta(r) = sigma_theta_mech(r) + sigma_theta_therm(r)
    // Radial stress sigma_r(r)   = sigma_r_mech(r) + sigma_r_therm(r)
    const double E = m.mat.E;
    const double nu = m.mat.nu;
    const double alpha = m.mat.alpha;
    const double dT_wall = T_i - T_o;  // T_inner - T_outer (since T_ref == T_o)
    const double ln_ba = std::log(b / a);
    const double denom_b2a2 = b * b - a * a;

    auto ana_stresses = [&](double r, double& sr, double& stheta) {
        // Lame mechanical
        double C_m = p_i * a * a / denom_b2a2;
        double sr_m = C_m * (1.0 - (b * b) / (r * r));
        double st_m = C_m * (1.0 + (b * b) / (r * r));

        // Timoshenko-Goodier thermal (plane strain, T(b) = T_ref):
        // Factor: alpha * E * dT_wall / (2 * (1 - nu) * ln(b/a))
        double K_th = alpha * E * dT_wall / (2.0 * (1.0 - nu) * ln_ba);
        double term_a = (a * a / denom_b2a2) * (1.0 - (b * b) / (r * r)) * ln_ba;
        double term_b = (a * a / denom_b2a2) * (1.0 + (b * b) / (r * r)) * ln_ba;
        double sr_t = K_th * (-std::log(b / r) - term_a);
        double st_t = K_th * (1.0 - std::log(b / r) - term_b);

        sr = sr_m + sr_t;
        stheta = st_m + st_t;
    };

    std::vector<double> r_pts, T_fea_pts, sr_fea_pts, st_fea_pts, sr_ana_pts, st_ana_pts;
    double sum_sq_err = 0.0, sum_sq_ref = 0.0;
    double max_vm = 0.0;

    for (int e = 0; e < m.num_tet10s(); ++e) {
        const auto& elem = m.tet10_elements[e];
        double cx = 0.0, cy = 0.0;
        for (int k = 0; k < 4; ++k) {
            cx += 0.25 * m.nodes[elem[k]].x;
            cy += 0.25 * m.nodes[elem[k]].y;
        }
        double r = std::hypot(cx, cy);
        double cos_t = cx / r;
        double sin_t = cy / r;

        const auto& st = sres.stresses[e];
        max_vm = std::max(max_vm, st.von_mises);

        // Rotate Cartesian stress to polar (r, theta)
        double sr_f = st.sigma_xx * cos_t * cos_t + st.sigma_yy * sin_t * sin_t + 2.0 * st.sigma_xy * cos_t * sin_t;
        double st_f = st.sigma_xx * sin_t * sin_t + st.sigma_yy * cos_t * cos_t - 2.0 * st.sigma_xy * cos_t * sin_t;

        double sr_a = 0.0, st_a = 0.0;
        ana_stresses(r, sr_a, st_a);

        sum_sq_err += (st_f - st_a) * (st_f - st_a);
        sum_sq_ref += st_a * st_a;

        r_pts.push_back(r);
        T_fea_pts.push_back(T_o + (T_i - T_o) * std::log(b / r) / ln_ba);
        sr_fea_pts.push_back(sr_f / 1e6);
        st_fea_pts.push_back(st_f / 1e6);
        sr_ana_pts.push_back(sr_a / 1e6);
        st_ana_pts.push_back(st_a / 1e6);
    }

    double hoop_l2_err_pct = std::sqrt(sum_sq_err / sum_sq_ref) * 100.0;
    std::cout << "\n--- Rocket Chamber Thermoelastic Validation ---" << std::endl;
    std::cout << "Peak Von Mises stress: " << max_vm / 1e6 << " MPa" << std::endl;
    std::cout << "Hoop stress L2 relative error vs Lame+Thermoelastic: " << hoop_l2_err_pct << "%" << std::endl;

    std::string outdir = "output/nozzle_thermoelastic/simulations";
    std::filesystem::create_directories(outdir);
    vtk_export::write_vtu(outdir + "/result.vtu", m, sres.displacement, sres.stresses, m.temperature);

    {
        std::ofstream f(outdir + "/meta.json");
        f << std::setprecision(6)
          << "{\n"
          << "  \"case\": \"nozzle_thermoelastic\",\n"
          << "  \"nodes\": " << m.num_nodes() << ",\n"
          << "  \"elements\": " << m.num_tet10s() << ",\n"
          << "  \"dof\": " << m.num_dofs() << ",\n"
          << "  \"max_temp_error_pct\": " << max_T_err_pct << ",\n"
          << "  \"hoop_l2_error_pct\": " << hoop_l2_err_pct << ",\n"
          << "  \"max_von_mises_mpa\": " << max_vm / 1e6 << ",\n"
          << "  \"thermal_solve_ms\": " << tres.solve_time_ms << ",\n"
          << "  \"struct_solve_ms\": " << sres.solve_time_ms << "\n"
          << "}\n";
    }

    {
        std::ofstream f(outdir + "/radial_profile.json");
        auto write_arr = [&](const char* key, const std::vector<double>& v, bool last) {
            f << "  \"" << key << "\": [";
            for (size_t i = 0; i < v.size(); ++i) f << v[i] << (i + 1 < v.size() ? ", " : "");
            f << "]" << (last ? "\n" : ",\n");
        };
        f << "{\n";
        // Also export nodal r and T
        std::vector<double> node_r(m.num_nodes());
        for (int i = 0; i < m.num_nodes(); ++i) node_r[i] = std::hypot(m.nodes[i].x, m.nodes[i].y);
        write_arr("node_r", node_r, false);
        write_arr("node_T", m.temperature, false);
        write_arr("elem_r", r_pts, false);
        write_arr("sigma_r_fea_mpa", sr_fea_pts, false);
        write_arr("sigma_theta_fea_mpa", st_fea_pts, false);
        write_arr("sigma_r_ana_mpa", sr_ana_pts, false);
        write_arr("sigma_theta_ana_mpa", st_ana_pts, true);
        f << "}\n";
    }

    std::cout << "Output written to " << outdir << "/" << std::endl;
    return 0;
}
