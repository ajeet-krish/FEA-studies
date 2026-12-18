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

// QDD actuator stator_core + stator_housing steady conduction.
// Volumetric copper loss in stator_core, Robin convection on housing exterior.
// Usage: FEA_QDDThermal <mesh.msh> <outdir> <power_W> <h_config.json>

struct HRegions {
    double fin = 45.0;
    double barrel = 30.0;
    double cap = 30.0;
};

static double parse_json_number(const std::string& text, const std::string& key, double fallback) {
    auto pos = text.find("\"" + key + "\"");
    if (pos == std::string::npos) return fallback;
    auto colon = text.find(':', pos);
    if (colon == std::string::npos) return fallback;
    std::istringstream iss(text.substr(colon + 1));
    double v = fallback;
    if (iss >> v) return v;
    return fallback;
}

int main(int argc, char* argv[]) {
    if (argc < 5) {
        std::cerr << "Usage: FEA_QDDThermal <mesh.msh> <outdir> <power_W> <h_config.json>\n";
        return 1;
    }
    std::string msh_path = argv[1];
    std::string outdir = argv[2];
    double power_w = std::atof(argv[3]);
    std::string h_path = argv[4];
    std::filesystem::create_directories(outdir);

    std::ifstream hf(h_path);
    std::string htxt((std::istreambuf_iterator<char>(hf)), std::istreambuf_iterator<char>());
    HRegions hr;
    hr.fin = parse_json_number(htxt, "fin_h", 45.0);
    hr.barrel = parse_json_number(htxt, "barrel_h", 30.0);
    hr.cap = parse_json_number(htxt, "cap_h", 30.0);
    double t_amb_k = parse_json_number(htxt, "ambient_temp_k", 298.15);
    double t_amb_c = t_amb_k - 273.15;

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
        if (m.element_material_ids[e] == core_mid) {
            std::array<Node, 10> en;
            for (int k = 0; k < 10; ++k) en[k] = m.nodes[m.tet10_elements[e][k]];
            // T10 volume from 4-point integration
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
    }
    double q_vol = power_w / std::max(core_vol, 1e-12);
    for (int e = 0; e < n_tet; ++e) {
        if (m.element_material_ids[e] == core_mid) q_elem[e] = q_vol;
    }
    std::cout << "QDD thermal: nodes=" << m.num_nodes() << " tet10=" << n_tet
              << " core_vol=" << core_vol * 1e9 << " mm^3 q_vol=" << q_vol / 1e6 << " MW/m^3\n";

    // Exterior T6/T3 faces and owner element
    std::map<std::array<int, 3>, int> face_count;
    std::map<std::array<int, 3>, int> face_owner;
    const int tet_face_corners[4][3] = {{0,2,1},{0,1,3},{1,2,3},{2,0,3}};
    for (int e = 0; e < n_tet; ++e) {
        const auto& elem = m.tet10_elements[e];
        for (int f = 0; f < 4; ++f) {
            std::array<int, 3> key = {elem[tet_face_corners[f][0]], elem[tet_face_corners[f][1]], elem[tet_face_corners[f][2]]};
            std::sort(key.begin(), key.end());
            face_count[key] += 1;
            face_owner[key] = e;
        }
    }

    std::vector<double> face_h;
    std::vector<std::vector<int>> conv_faces;
    std::vector<int> face_owner_list;
    std::vector<double> face_areas;
    double area_fin = 0.0, area_barrel = 0.0, area_cap = 0.0;
    double gu[6], gv[6], gw[6];
    loads_3d::TriGauss6::points(gu, gv, gw);

    auto eval_face_area_centroid = [&](const std::vector<int>& face, Node& c, double& area) {
        area = 0.0;
        c = {0.0, 0.0, 0.0};
        std::vector<double> N;
        for (int g = 0; g < loads_3d::TriGauss6::NGP; ++g) {
            Node pos;
            std::array<double, 3> nh;
            double ja = 0.0;
            loads_3d::eval_face_geometry(m, face, gu[g], gv[g], N, pos, nh, ja);
            double w = ja * gw[g];
            area += w;
            c.x += pos.x * w;
            c.y += pos.y * w;
            c.z += pos.z * w;
        }
        if (area > 0.0) { c.x /= area; c.y /= area; c.z /= area; }
    };

    for (auto face : m.surface_sets["boundary_faces"]) {
        if (face.size() < 6) continue;
        std::array<int, 3> key = {face[0], face[1], face[2]};
        std::sort(key.begin(), key.end());
        if (face_count[key] != 1) continue;
        int owner = face_owner[key];
        if (owner < 0 || owner >= n_tet) continue;
        if (m.element_material_ids[owner] != 0) continue; // housing only for external convection

        // Outward orientation
        const auto& elem = m.tet10_elements[owner];
        Node tet_c{0,0,0};
        for (int k = 0; k < 4; ++k) {
            tet_c.x += 0.25 * m.nodes[elem[k]].x;
            tet_c.y += 0.25 * m.nodes[elem[k]].y;
            tet_c.z += 0.25 * m.nodes[elem[k]].z;
        }
        Node pos;
        std::array<double, 3> nh;
        double ja = 0.0;
        std::vector<double> N;
        loads_3d::eval_face_geometry(m, face, 1.0/3.0, 1.0/3.0, N, pos, nh, ja);
        double dot = nh[0]*(pos.x - tet_c.x) + nh[1]*(pos.y - tet_c.y) + nh[2]*(pos.z - tet_c.z);
        if (dot < 0.0) {
            std::swap(face[1], face[2]);
            std::swap(face[3], face[5]);
        }
        Node c;
        double area = 0.0;
        eval_face_area_centroid(face, c, area);
        double r = std::hypot(c.x, c.y);
        bool external = (r >= 0.0415) || (c.z <= 0.0058) || (c.z >= 0.0362);
        if (!external) continue;

        double h = hr.barrel;
        // Fins occupy z 8.7..21 mm with r > 42 mm, or root fillet zone.
        if (r > 0.0422 && c.z >= 0.0080 && c.z <= 0.0212) {
            h = hr.fin;
            area_fin += area * 1e4;
        } else if (c.z <= 0.0058 || c.z >= 0.0362) {
            h = hr.cap;
            area_cap += area * 1e4;
        } else {
            area_barrel += area * 1e4;
        }
        conv_faces.push_back(face);
        face_h.push_back(h);
        face_owner_list.push_back(owner);
        face_areas.push_back(area);
    }

    thermal_3d::Thermal3DConfig tcfg;
    tcfg.solver = has_eigen_backend() ? LinearSolverType::EIGEN_LDLT : LinearSolverType::CG;
    tcfg.cg_max_iter = 20000;
    tcfg.cg_tol = 1e-10;
    tcfg.verbose = true;
    thermal_3d::Thermal3DConvection conv;
    conv.faces = conv_faces;
    conv.face_h = face_h;
    conv.T_inf = t_amb_k;
    auto tres = thermal_3d::solve_thermal_3d(
        m, {}, {}, {conv}, 0.0, tcfg, {}, q_elem);
    if (!tres.success) {
        std::cerr << "Thermal solve did not converge\n";
        return 1;
    }
    m.temperature = tres.temperature;

    double tmax_core = -1e9, tmax_house = -1e9, tmin_core = 1e9, tmin_house = 1e9;
    double t_sum_core = 0.0, t_sum_house = 0.0;
    int n_core = 0, n_house = 0;
    std::vector<int> node_is_core(m.num_nodes(), 0);
    for (int e = 0; e < n_tet; ++e) {
        if (m.element_material_ids[e] == core_mid) {
            for (int k = 0; k < 10; ++k) node_is_core[m.tet10_elements[e][k]] = 1;
        }
    }
    for (int i = 0; i < m.num_nodes(); ++i) {
        double tc = m.temperature[i] - 273.15;
        if (node_is_core[i]) {
            tmax_core = std::max(tmax_core, tc);
            tmin_core = std::min(tmin_core, tc);
            t_sum_core += tc; ++n_core;
        } else {
            tmax_house = std::max(tmax_house, tc);
            tmin_house = std::min(tmin_house, tc);
            t_sum_house += tc; ++n_house;
        }
    }

    // Convective heat loss and surface mean temp
    double q_conv = 0.0;
    double area_total_cm2 = 0.0;
    double t_face_area_weighted = 0.0;
    std::vector<double> Nf;
    for (size_t fi = 0; fi < conv_faces.size(); ++fi) {
        const auto& face = conv_faces[fi];
        double area = 0.0;
        double tf = 0.0;
        int nfn = static_cast<int>(face.size());
        double tface = 0.0;
        // corner nodes first three
        for (int g = 0; g < loads_3d::TriGauss6::NGP; ++g) {
            Node pos;
            std::array<double, 3> nh;
            double ja = 0.0;
            loads_3d::eval_face_geometry(m, face, gu[g], gv[g], Nf, pos, nh, ja);
            double w = ja * gw[g];
            double tg = 0.0;
            for (int i = 0; i < nfn; ++i) tg += Nf[i] * m.temperature[face[i]];
            tface += tg * w;
            area += w;
        }
        if (area > 0.0) {
            tface /= area;
            q_conv += face_h[fi] * area * (tface - t_amb_k);
            t_face_area_weighted += tface * area;
            area_total_cm2 += area * 1e4;
        }
        (void)tf;
    }
    double t_surface_mean_c = area_total_cm2 > 0 ? (t_face_area_weighted / (area_total_cm2 * 1e-4)) - 273.15 : 0.0;
    double rth_total = (tmax_core - t_amb_c) / std::max(power_w, 1e-9);
    double rth_housing_air = (t_surface_mean_c - t_amb_c) / std::max(power_w, 1e-9);
    double energy_err_pct = 100.0 * (q_conv - power_w) / std::max(power_w, 1e-9);

    // Write temperature node binary (x y z T_K) for contour plotting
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
       << "  \"energy_balance_error_pct\": " << energy_err_pct << ",\n"
       << "  \"conv_area_cm2\": " << area_total_cm2 << ",\n"
       << "  \"conv_area_fin_cm2\": " << area_fin << ",\n"
       << "  \"conv_area_barrel_cm2\": " << area_barrel << ",\n"
       << "  \"conv_area_cap_cm2\": " << area_cap << ",\n"
       << "  \"h_fin\": " << hr.fin << ",\n"
       << "  \"h_barrel\": " << hr.barrel << ",\n"
       << "  \"h_cap\": " << hr.cap << ",\n"
       << "  \"core_volume_mm3\": " << core_vol * 1e9 << ",\n"
       << "  \"solve_time_ms\": " << tres.solve_time_ms << ",\n"
       << "  \"cg_iterations\": " << tres.cg_iterations << "\n"
       << "}\n";

    std::cout << "Tmax core " << tmax_core << " C, housing " << tmax_house << " C, "
              << "Rth_total " << rth_total << " C/W, energy err " << energy_err_pct << "%\n";
    return 0;
}
