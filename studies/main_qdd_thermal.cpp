#include "fea.hpp"
#include "gmsh_io.hpp"
#include "loads_3d.hpp"
#include "thermal_3d.hpp"
#include "qdd_fea_common.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

// QDD stator_core + stator_housing steady conduction.
// Volumetric loss in stator_core; Robin convection (and optional linearized
// radiation folded into face h) on exposed housing surfaces.
// Usage: FEA_QDDThermal <mesh.msh> <outdir> <power_W> <h_config.json>

struct HConfig {
    double fin = 3.0, barrel = 3.0, cap = 3.0;
    double ambient_k = 298.15;
    bool radiation = false;
    double eps_exposed = 0.80;
    double eps_cavity = 0.67;
};

static double parse_num(const std::string& text, const std::string& key, double fallback) {
    auto pos = text.find("\"" + key + "\"");
    if (pos == std::string::npos) return fallback;
    auto colon = text.find(':', pos);
    if (colon == std::string::npos) return fallback;
    std::istringstream iss(text.substr(colon + 1));
    double v = fallback;
    if (iss >> v) return v;
    return fallback;
}
static bool parse_bool(const std::string& text, const std::string& key, bool fallback) {
    auto pos = text.find("\"" + key + "\"");
    if (pos == std::string::npos) return fallback;
    auto colon = text.find(':', pos);
    if (colon == std::string::npos) return fallback;
    std::string rest = text.substr(colon + 1, 12);
    if (rest.find("true") != std::string::npos) return true;
    if (rest.find("false") != std::string::npos) return false;
    return fallback;
}

int main(int argc, char* argv[]) {
    if (argc < 5) {
        std::cerr << "Usage: FEA_QDDThermal <mesh.msh> <outdir> <power_W> <h_config.json>\n";
        return 1;
    }
    std::string msh_path = argv[1], outdir = argv[2], h_path = argv[4];
    double power_w = std::atof(argv[3]);
    std::filesystem::create_directories(outdir);

    std::ifstream hf(h_path);
    std::string htxt((std::istreambuf_iterator<char>(hf)), std::istreambuf_iterator<char>());
    HConfig hc;
    hc.fin = parse_num(htxt, "fin_h", 3.0);
    hc.barrel = parse_num(htxt, "barrel_h", 3.0);
    hc.cap = parse_num(htxt, "cap_h", 3.0);
    hc.ambient_k = parse_num(htxt, "ambient_temp_k", 298.15);
    hc.radiation = parse_bool(htxt, "radiation_enabled", false);
    hc.eps_exposed = parse_num(htxt, "emissivity_exposed", 0.80);
    hc.eps_cavity = parse_num(htxt, "emissivity_cavity", 0.67);
    const double T_amb = hc.ambient_k;
    const double t_amb_c = T_amb - 273.15;
    const double SIGMA = 5.670374419e-8;
    const bool is_v2 = msh_path.find("v2") != std::string::npos;
    const double fin_r = is_v2 ? 0.048 : 0.046;

    Mesh m = gmsh_io::load_msh(msh_path);
    qdd::clean_degenerate_tet10(m);
    if (m.volume_sets.find("housing") == m.volume_sets.end() ||
        m.volume_sets.find("core") == m.volume_sets.end()) {
        std::cerr << "Missing housing/core physical volumes in " << msh_path << "\n";
        return 1;
    }
    Material al = {69.0e9, 0.33, 2700.0, 0.01, 23.6e-6, 167.0, 897.0};
    Material core = {50.0e9, 0.30, 7600.0, 0.01, 16.0e-6, 40.0, 450.0};
    m.assign_volume_material("housing", al);
    m.assign_volume_material("core", core);
    int core_mid = 1;

    int n_tet = m.num_tet10s();
    std::vector<double> q_elem(n_tet, 0.0);
    double core_vol = 0.0;
    for (int e = 0; e < n_tet; ++e) {
        if (m.element_material_ids[e] != core_mid) continue;
        std::array<Node, 10> en;
        for (int k = 0; k < 10; ++k) en[k] = m.nodes[m.tet10_elements[e][k]];
        const double a = (5.0 + 3.0 * std::sqrt(5.0)) / 20.0;
        const double b = (5.0 - std::sqrt(5.0)) / 20.0;
        const double gp[4][3] = {{b,b,b},{a,b,b},{b,a,b},{b,b,a}};
        double vol = 0.0;
        for (int g = 0; g < 4; ++g) {
            auto J = elements::T10Element::jacobian(en, gp[g][0], gp[g][1], gp[g][2]);
            vol += std::abs(elements::T10Element::det3(J)) / 24.0;
        }
        core_vol += vol;
    }
    double q_vol = power_w / std::max(core_vol, 1e-12);
    for (int e = 0; e < n_tet; ++e) if (m.element_material_ids[e] == core_mid) q_elem[e] = q_vol;
    std::cout << "QDD thermal: nodes=" << m.num_nodes() << " tet10=" << n_tet
              << " core_vol=" << core_vol * 1e9 << " mm^3 q_vol=" << q_vol / 1e6 << " MW/m^3\n";

    std::map<std::array<int, 3>, int> face_count, face_owner;
    const int tet_face_corners[4][3] = {{0,2,1},{0,1,3},{1,2,3},{2,0,3}};
    for (int e = 0; e < n_tet; ++e) {
        const auto& el = m.tet10_elements[e];
        for (int f = 0; f < 4; ++f) {
            std::array<int, 3> key = {el[tet_face_corners[f][0]], el[tet_face_corners[f][1]], el[tet_face_corners[f][2]]};
            std::sort(key.begin(), key.end());
            face_count[key] += 1; face_owner[key] = e;
        }
    }

    double gu[6], gv[6], gw[6];
    loads_3d::TriGauss6::points(gu, gv, gw);
    std::vector<double> N;
    auto face_area_centroid = [&](const std::vector<int>& face, Node& c, double& area, std::array<double,3>& nh_avg) {
        area = 0.0; c = {0,0,0}; nh_avg = {0,0,0};
        for (int g = 0; g < loads_3d::TriGauss6::NGP; ++g) {
            Node pos; std::array<double,3> nh; double ja = 0.0;
            loads_3d::eval_face_geometry(m, face, gu[g], gv[g], N, pos, nh, ja);
            double w = ja * gw[g];
            area += w;
            c.x += pos.x * w; c.y += pos.y * w; c.z += pos.z * w;
            for (int k = 0; k < 3; ++k) nh_avg[k] += nh[k] * w;
        }
        if (area > 0) {
            c.x /= area; c.y /= area; c.z /= area;
            double nn = std::sqrt(nh_avg[0]*nh_avg[0]+nh_avg[1]*nh_avg[1]+nh_avg[2]*nh_avg[2]);
            if (nn > 1e-12) for (int k = 0; k < 3; ++k) nh_avg[k] /= nn;
        }
    };

    std::vector<std::vector<int>> conv_faces;
    std::vector<int> face_group; // 0 fin tips, 1 barrel/lugs, 2 end, 3 fin sidewalls
    double area_fin_sides = 0, area_fin_tips = 0, area_barrel_lugs = 0, area_end = 0;
    double area_hidden_bottom = 0, area_hidden_top = 0;
    for (auto face : m.surface_sets["boundary_faces"]) {
        if (face.size() < 6) continue;
        std::array<int, 3> key = {face[0], face[1], face[2]};
        std::sort(key.begin(), key.end());
        if (face_count[key] != 1) continue;
        int owner = face_owner[key];
        if (owner < 0 || owner >= n_tet) continue;
        if (m.element_material_ids[owner] != 0) continue;
        const auto& elem = m.tet10_elements[owner];
        Node tet_c{0,0,0};
        for (int k = 0; k < 4; ++k) {
            tet_c.x += 0.25 * m.nodes[elem[k]].x;
            tet_c.y += 0.25 * m.nodes[elem[k]].y;
            tet_c.z += 0.25 * m.nodes[elem[k]].z;
        }
        Node pos; std::array<double,3> nh; double ja = 0.0;
        loads_3d::eval_face_geometry(m, face, 1.0/3.0, 1.0/3.0, N, pos, nh, ja);
        double dot = nh[0]*(pos.x - tet_c.x) + nh[1]*(pos.y - tet_c.y) + nh[2]*(pos.z - tet_c.z);
        if (dot < 0.0) {
            std::swap(face[1], face[2]); std::swap(face[3], face[5]);
        }
        Node c; double area = 0.0; std::array<double,3> navg;
        face_area_centroid(face, c, area, navg);
        double r = std::hypot(c.x, c.y);
        double nz = std::abs(navg[2]);
        bool hidden_bottom = (std::abs(c.z - 0.005) < 0.0008 && r < 0.0446);
        bool hidden_top = (std::abs(c.z - 0.037) < 0.0008 && r > 0.0368 && r < 0.0426);
        if (hidden_bottom) { area_hidden_bottom += area * 1e4; continue; }
        if (hidden_top) { area_hidden_top += area * 1e4; continue; }
        bool external = (r >= 0.0412) || (c.z <= 0.0058) || (c.z >= 0.0362);
        if (!external) continue;
        bool in_fin_zone = (c.z >= 0.0080 && c.z <= 0.0212 && r > 0.0415);
        int grp = 2;
        if (in_fin_zone) {
            if (nz > 0.5) {
                grp = 3; area_fin_sides += area * 1e4;
            } else if (r > fin_r - 0.0008) {
                grp = 0; area_fin_tips += area * 1e4;
            } else if (r > 0.04215) {
                grp = 3; area_fin_sides += area * 1e4;
            } else {
                grp = 1; area_barrel_lugs += area * 1e4;
            }
        } else if (c.z <= 0.0082 || c.z >= 0.0368) {
            // exposed end/step faces (hidden mating faces were removed above)
            grp = 2; area_end += area * 1e4;
        } else {
            grp = 1; area_barrel_lugs += area * 1e4;
        }
        conv_faces.push_back(face);
        face_group.push_back(grp);
    }
    double area_housing_total = area_fin_sides + area_fin_tips + area_barrel_lugs + area_end;
    std::cout << "Area breakdown (cm2): fin_sides=" << area_fin_sides
              << " fin_tips=" << area_fin_tips
              << " fin_total=" << area_fin_sides + area_fin_tips
              << " barrel_lugs=" << area_barrel_lugs
              << " housing_end=" << area_end
              << " housing_external_total=" << area_housing_total
              << " hidden_mating_excluded(bottom=" << area_hidden_bottom << ",top=" << area_hidden_top << ")"
              << " omitted_encoder_cap_end=72.96 omitted_carrier_output_end=36.47\n";

    auto face_avg_temp = [&](const std::vector<int>& face) {
        double area = 0.0, tsum = 0.0;
        for (int g = 0; g < loads_3d::TriGauss6::NGP; ++g) {
            Node pos; std::array<double,3> nh; double ja = 0.0;
            loads_3d::eval_face_geometry(m, face, gu[g], gv[g], N, pos, nh, ja);
            double w = ja * gw[g];
            double tg = 0.0;
            for (size_t i = 0; i < face.size(); ++i) tg += N[i] * m.temperature[face[i]];
            tsum += tg * w; area += w;
        }
        return area > 0 ? tsum / area : T_amb;
    };

    auto conv_h = [&](size_t fi) {
        int g = face_group[fi];
        return (g == 0 || g == 3) ? hc.fin : (g == 1 ? hc.barrel : hc.cap);
    };
    std::vector<double> h_face(conv_faces.size(), 0.0);
    for (size_t i = 0; i < conv_faces.size(); ++i) h_face[i] = conv_h(i);

    thermal_3d::Thermal3DConfig tcfg;
    tcfg.solver = has_eigen_backend() ? LinearSolverType::EIGEN_LDLT : LinearSolverType::CG;
    tcfg.cg_max_iter = 20000; tcfg.cg_tol = 1e-10; tcfg.verbose = false;
    thermal_3d::Thermal3DResult tres;
    double q_conv = 0.0, q_rad = 0.0, q_total = 0.0;
    double t_surface_mean_c = 0.0;
    int rad_iters = 0;
    for (int iter = 0; iter < (hc.radiation ? 5 : 1); ++iter) {
        thermal_3d::Thermal3DConvection conv;
        conv.faces = conv_faces; conv.face_h = h_face; conv.T_inf = T_amb;
        tres = thermal_3d::solve_thermal_3d(m, {}, {}, {conv}, 0.0, tcfg, {}, q_elem);
        if (!tres.success) { std::cerr << "Thermal solve did not converge\n"; return 1; }
        m.temperature = tres.temperature;
        if (!hc.radiation) break;
        ++rad_iters;
        double max_change = 0.0;
        q_conv = 0.0; q_rad = 0.0;
        double tarea = 0.0;
        for (size_t fi = 0; fi < conv_faces.size(); ++fi) {
            double Tf = face_avg_temp(conv_faces[fi]);
            double area = 0.0;
            // area already counted; integrate directly
            for (int g = 0; g < loads_3d::TriGauss6::NGP; ++g) {
                Node pos; std::array<double,3> nh; double ja = 0.0;
                loads_3d::eval_face_geometry(m, conv_faces[fi], gu[g], gv[g], N, pos, nh, ja);
                area += ja * gw[g];
            }
            double hc_val = conv_h(fi);
            double eps = face_group[fi] == 3 ? hc.eps_cavity : hc.eps_exposed;
            double hrad = eps * SIGMA * (Tf*Tf + T_amb*T_amb) * (Tf + T_amb);
            double hnew = hc_val + hrad;
            max_change = std::max(max_change, std::abs(hnew - h_face[fi]) / std::max(hnew, 1e-9));
            h_face[fi] = hnew;
            q_conv += hc_val * area * (Tf - T_amb);
            q_rad += hrad * area * (Tf - T_amb);
            q_total += 0; (void)eps;
            tarea += Tf * area;
        }
        if (iter > 0 && max_change < 0.002) break;
    }

    double tmax_core = -1e9, tmax_house = -1e9, tmin_core = 1e9, tmin_house = 1e9;
    double t_sum_core = 0.0, t_sum_house = 0.0;
    int n_core = 0, n_house = 0;
    std::vector<int> node_is_core(m.num_nodes(), 0);
    for (int e = 0; e < n_tet; ++e) {
        if (m.element_material_ids[e] == core_mid)
            for (int k = 0; k < 10; ++k) node_is_core[m.tet10_elements[e][k]] = 1;
    }
    for (int i = 0; i < m.num_nodes(); ++i) {
        double tc = m.temperature[i] - 273.15;
        if (node_is_core[i]) { tmax_core = std::max(tmax_core, tc); tmin_core = std::min(tmin_core, tc); t_sum_core += tc; ++n_core; }
        else { tmax_house = std::max(tmax_house, tc); tmin_house = std::min(tmin_house, tc); t_sum_house += tc; ++n_house; }
    }
    double area_total = 0.0, t_face_area_weighted = 0.0;
    if (!hc.radiation) {
        q_conv = 0; q_rad = 0;
        for (size_t fi = 0; fi < conv_faces.size(); ++fi) {
            double Tf = face_avg_temp(conv_faces[fi]);
            double area = 0.0;
            for (int g = 0; g < loads_3d::TriGauss6::NGP; ++g) {
                Node pos; std::array<double,3> nh; double ja = 0.0;
                loads_3d::eval_face_geometry(m, conv_faces[fi], gu[g], gv[g], N, pos, nh, ja);
                area += ja * gw[g];
            }
            q_conv += h_face[fi] * area * (Tf - T_amb);
            area_total += area;
            t_face_area_weighted += Tf * area;
        }
    } else {
        for (size_t fi = 0; fi < conv_faces.size(); ++fi) {
            double Tf = face_avg_temp(conv_faces[fi]);
            double area = 0.0;
            for (int g = 0; g < loads_3d::TriGauss6::NGP; ++g) {
                Node pos; std::array<double,3> nh; double ja = 0.0;
                loads_3d::eval_face_geometry(m, conv_faces[fi], gu[g], gv[g], N, pos, nh, ja);
                area += ja * gw[g];
            }
            area_total += area;
            t_face_area_weighted += Tf * area;
        }
    }
    q_total = q_conv + q_rad;
    t_surface_mean_c = (area_total > 0) ? (t_face_area_weighted / area_total) - 273.15 : 0.0;
    double rth_total = (tmax_core - t_amb_c) / std::max(power_w, 1e-9);
    double rth_housing_air = (t_surface_mean_c - t_amb_c) / std::max(power_w, 1e-9);
    double energy_err_pct = 100.0 * (q_total - power_w) / std::max(power_w, 1e-9);

    {
        std::ofstream f(outdir + "/temperature_nodes.bin", std::ios::binary);
        uint32_t n = m.num_nodes();
        f.write(reinterpret_cast<const char*>(&n), sizeof(n));
        for (int i = 0; i < n; ++i) {
            float vals[4] = {(float)m.nodes[i].x, (float)m.nodes[i].y, (float)m.nodes[i].z, (float)m.temperature[i]};
            f.write(reinterpret_cast<const char*>(vals), sizeof(vals));
        }
    }

    std::ofstream js(outdir + "/thermal_result.json");
    js << std::setprecision(8)
       << "{\n"
       << "  \"power_w\": " << power_w << ",\n"
       << "  \"ambient_temp_c\": " << t_amb_c << ",\n"
       << "  \"radiation_enabled\": " << (hc.radiation ? "true" : "false") << ",\n"
       << "  \"emissivity_exposed\": " << hc.eps_exposed << ",\n"
       << "  \"emissivity_cavity\": " << hc.eps_cavity << ",\n"
       << "  \"radiation_iterations\": " << rad_iters << ",\n"
       << "  \"max_core_temp_c\": " << tmax_core << ",\n"
       << "  \"min_core_temp_c\": " << tmin_core << ",\n"
       << "  \"max_housing_temp_c\": " << tmax_house << ",\n"
       << "  \"min_housing_temp_c\": " << tmin_house << ",\n"
       << "  \"mean_core_temp_c\": " << (t_sum_core / std::max(1, n_core)) << ",\n"
       << "  \"mean_housing_temp_c\": " << (t_sum_house / std::max(1, n_house)) << ",\n"
       << "  \"mean_surface_temp_c\": " << t_surface_mean_c << ",\n"
       << "  \"rth_winding_ambient_c_per_w\": " << rth_total << ",\n"
       << "  \"rth_housing_ambient_c_per_w\": " << rth_housing_air << ",\n"
       << "  \"q_convective_w\": " << q_conv << ",\n"
       << "  \"q_radiative_w\": " << q_rad << ",\n"
       << "  \"q_total_w\": " << q_total << ",\n"
       << "  \"energy_balance_error_pct\": " << energy_err_pct << ",\n"
       << "  \"conv_area_cm2\": " << area_total * 1e4 << ",\n"
       << "  \"area_fin_sides_cm2\": " << area_fin_sides << ",\n"
       << "  \"area_fin_tips_cm2\": " << area_fin_tips << ",\n"
       << "  \"area_fin_total_cm2\": " << area_fin_sides + area_fin_tips << ",\n"
       << "  \"area_barrel_lugs_cm2\": " << area_barrel_lugs << ",\n"
       << "  \"area_housing_end_cm2\": " << area_end << ",\n"
       << "  \"area_housing_external_total_cm2\": " << area_housing_total << ",\n"
       << "  \"area_hidden_mating_excluded_cm2\": " << area_hidden_bottom + area_hidden_top << ",\n"
       << "  \"area_omitted_encoder_cap_end_cm2\": 72.96,\n"
       << "  \"area_omitted_carrier_output_end_cm2\": 36.47,\n"
       << "  \"h_fin\": " << hc.fin << ",\n"
       << "  \"h_barrel\": " << hc.barrel << ",\n"
       << "  \"h_cap\": " << hc.cap << ",\n"
       << "  \"core_volume_mm3\": " << core_vol * 1e9 << ",\n"
       << "  \"solve_time_ms\": " << tres.solve_time_ms << ",\n"
       << "  \"cg_iterations\": " << tres.cg_iterations << "\n"
       << "}\n";
    std::cout << "Tmax core " << tmax_core << " C, housing " << tmax_house << " C, "
              << "Rth_total " << rth_total << " C/W, Q_conv " << q_conv << " W, Q_rad " << q_rad
              << " W, energy err " << energy_err_pct << "%\n";
    return 0;
}
