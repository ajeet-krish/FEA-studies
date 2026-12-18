#include "fea.hpp"
#include "dynamics.hpp"
#include "gmsh_io.hpp"
#include "loads_3d.hpp"
#include "interface_3d.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <vector>

using namespace interface_3d;

namespace {

struct ContactPair {
    int slave = -1;
    std::vector<int> masters;
    std::vector<double> weights;
    double x = 0.0, y = 0.0;
};

void compact_and_scale(Mesh& m) {
    // Scale from mm (STEP import) to meters
    for (auto& n : m.nodes) { n.x *= 1e-3; n.y *= 1e-3; n.z *= 1e-3; }
    // Mark nodes used by T10 elements
    std::vector<int> old2new(m.nodes.size(), -1);
    std::vector<Node> new_nodes;
    for (const auto& el : m.tet10_elements) {
        for (int k = 0; k < 10; ++k) {
            int old = el[k];
            if (old >= 0 && old < static_cast<int>(old2new.size()) && old2new[old] < 0) {
                old2new[old] = static_cast<int>(new_nodes.size());
                new_nodes.push_back(m.nodes[old]);
            }
        }
    }
    for (auto& el : m.tet10_elements) {
        for (int k = 0; k < 10; ++k) el[k] = old2new[el[k]];
    }
    m.nodes = new_nodes;
    m.dirichlet.clear();
    m.neumann.clear();
    m.springs.clear();
    m.tie_constraints.clear();
    m.point_masses.clear();
    m.surface_sets.clear();
    m.node_sets.clear();
    m.volume_sets.clear();
}

int classify_body(double minz, double maxz) {
    if (minz < 0.005) return 0;           // base
    if (minz >= 0.0135) return 1;         // lid
    return 2;                             // O-ring
}

void assign_bodies_and_materials(Mesh& m, std::vector<int>& body_of_node,
                                 std::map<int, int>& tag_to_body,
                                 std::map<int, std::vector<int>>& tag_faces) {
    const int ne = m.num_tet10s();
    std::map<int, std::array<double, 6>> bbox;  // minx,miny,minz,maxx,maxy,maxz
    tag_to_body.clear();
    for (int e = 0; e < ne; ++e) {
        int tag = (e < static_cast<int>(m.element_entity_tags.size())) ? m.element_entity_tags[e] : 0;
        auto& bb = bbox[tag];
        if (bb[2] == 0.0 && bb[5] == 0.0) {
            bb = {1e30, 1e30, 1e30, -1e30, -1e30, -1e30};
        }
        for (int k = 0; k < 10; ++k) {
            const Node& p = m.nodes[m.tet10_elements[e][k]];
            bb[0] = std::min(bb[0], p.x); bb[1] = std::min(bb[1], p.y); bb[2] = std::min(bb[2], p.z);
            bb[3] = std::max(bb[3], p.x); bb[4] = std::max(bb[4], p.y); bb[5] = std::max(bb[5], p.z);
        }
    }
    for (const auto& kv : bbox) {
        int body = classify_body(kv.second[2], kv.second[5]);
        tag_to_body[kv.first] = body;
        tag_faces[body].push_back(kv.first);
    }

    Material al{68.9e9, 0.33, 2700.0, 0.01, 23.6e-6, 167.0, 896.0};
    Material epdm{7.0e6, 0.49, 1300.0, 0.01, 0.0, 0.25, 1900.0};
    m.mat = al;
    m.materials.clear();
    m.materials.push_back(al);   // id 0
    m.materials.push_back(epdm); // id 1
    m.element_material_ids.assign(ne, 0);
    body_of_node.assign(m.num_nodes(), -1);
    for (int e = 0; e < ne; ++e) {
        int tag = (e < static_cast<int>(m.element_entity_tags.size())) ? m.element_entity_tags[e] : 0;
        int body = tag_to_body[tag];
        if (body == 2) m.element_material_ids[e] = 1;
        for (int k = 0; k < 10; ++k) body_of_node[m.tet10_elements[e][k]] = body;
    }
}

double centerline_sdf(double x, double y) {
    // Signed distance to O-ring centerline rounded rectangle, in meters
    const double hx = 0.0655, hy = 0.0455, r = 0.006;
    double qx = std::abs(x) - (hx - r);
    double qy = std::abs(y) - (hy - r);
    double ax = std::max(qx, 0.0), ay = std::max(qy, 0.0);
    double outside = std::sqrt(ax * ax + ay * ay);
    double inside = std::min(std::max(qx, qy), 0.0);
    return outside + inside - r;
}

double cavity_sdf_m(double x, double y) {
    const double hx = 0.061, hy = 0.041, r = 0.0025;
    double qx = std::abs(x) - (hx - r);
    double qy = std::abs(y) - (hy - r);
    double ax = std::max(qx, 0.0), ay = std::max(qy, 0.0);
    double outside = std::sqrt(ax * ax + ay * ay);
    double inside = std::min(std::max(qx, qy), 0.0);
    return outside + inside - r;
}

const std::vector<std::pair<double, double>> BOLT_XY = [] {
    std::vector<std::pair<double, double>> b;
    for (double x : {-0.072, -0.036, 0.0, 0.036, 0.072}) {
        b.push_back({x, 0.052});
        b.push_back({x, -0.052});
    }
    b.push_back({-0.072, 0.0});
    b.push_back({0.072, 0.0});
    return b;
}();

const std::vector<std::pair<double, double>> LUG_XY = {
    {0.064, 0.068}, {-0.064, 0.068}, {0.064, -0.068}, {-0.064, -0.068}
};

const std::vector<std::pair<double, double>> PIN_XY = [] {
    std::vector<std::pair<double, double>> p;
    for (double x : {-0.040, -0.024, -0.008, 0.008, 0.024, 0.040})
        for (double y : {-0.030, -0.020, -0.010, 0.0, 0.010, 0.020, 0.030})
            p.push_back({x, y});
    for (double x : {-0.048, -0.032, -0.016, 0.0, 0.016, 0.032, 0.048})
        for (double y : {-0.035, -0.025, -0.015, -0.005, 0.005, 0.015, 0.025, 0.035})
            p.push_back({x, y});
    return p;
}();

void fix_lugs(Mesh& m, const std::vector<int>& body_of_node) {
    int count = 0;
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (body_of_node[i] != 0) continue;
        const Node& p = m.nodes[i];
        if (p.z < -0.0002 || p.z > 0.0082) continue;
        bool on_lug = false;
        for (const auto& c : LUG_XY) {
            double r = std::hypot(p.x - c.first, p.y - c.second);
            if (r > 0.0022 && r < 0.0033) { on_lug = true; break; }
        }
        if (on_lug) {
            m.dirichlet.push_back({i, 0, 0.0});
            m.dirichlet.push_back({i, 1, 0.0});
            m.dirichlet.push_back({i, 2, 0.0});
            count++;
        }
    }
    std::cout << "  M5 lug hole constrained nodes: " << count << std::endl;
}

std::vector<int> select_faces_by_tag(const std::map<int, std::vector<int>>& tag_faces, int body) {
    auto it = tag_faces.find(body);
    if (it == tag_faces.end()) return {};
    return it->second;
}

std::vector<T6Face3D> faces_for_body(const Mesh& m,
                                     const std::map<int, int>& tag_to_body,
                                     int body) {
    std::vector<T6Face3D> out;
    std::set<int> tags;
    for (const auto& kv : tag_to_body) if (kv.second == body) tags.insert(kv.first);
    for (int tag : tags) {
        auto fs = extract_boundary_faces_t10(m, tag);
        out.insert(out.end(), fs.begin(), fs.end());
    }
    return out;
}

bool near_bolt(double x, double y, double radius) {
    for (const auto& b : BOLT_XY) {
        if (std::hypot(x - b.first, y - b.second) <= radius) return true;
    }
    return false;
}

// --------------------------------------------------------------------------
// Modal analysis driver
// --------------------------------------------------------------------------
int run_modal(const std::string& mesh_path, const std::string& variant,
              const std::string& out_dir) {
    std::filesystem::create_directories(out_dir);
    Mesh m = gmsh_io::load_msh(mesh_path);
    compact_and_scale(m);
    std::vector<int> body_of_node;
    std::map<int, int> tag_to_body;
    std::map<int, std::vector<int>> tag_faces;
    assign_bodies_and_materials(m, body_of_node, tag_to_body, tag_faces);
    std::cout << "Modal " << variant << ": nodes=" << m.num_nodes()
              << " T10=" << m.num_tet10s() << " dof=" << m.num_dofs() << std::endl;

    // Constraints: fix 4 M5 lug hole cylindrical surfaces
    fix_lugs(m, body_of_node);

    // Lumped point masses on pad top surfaces (Pad 1 = 1.0 kg, Pad 2 = 0.5 kg)
    struct PadSel { double x0, x1, y0, y1, mass; const char* name; };
    std::vector<PadSel> pads = {
        {-0.052, 0.0, -0.026, 0.026, 1.0, "pad1"},
        {0.017, 0.051, -0.026, 0.026, 0.5, "pad2"},
    };
    for (const auto& pad : pads) {
        std::vector<int> nodes;
        for (int i = 0; i < m.num_nodes(); ++i) {
            if (body_of_node[i] != 1) continue;
            const Node& p = m.nodes[i];
            if (std::abs(p.z - 0.0195) > 2.5e-5) continue;
            if (p.x >= pad.x0 && p.x <= pad.x1 && p.y >= pad.y0 && p.y <= pad.y1) {
                nodes.push_back(i);
            }
        }
        double each = pad.mass / std::max<size_t>(1, nodes.size());
        for (int nid : nodes) m.point_masses.push_back({nid, each});
        std::cout << "  " << pad.name << " top nodes=" << nodes.size()
                  << " total mass=" << pad.mass << " kg ("
                  << each << " kg/node)" << std::endl;
    }

    // Faces for interface tie: base top z=14 and lid underside z=14
    auto base_faces = faces_for_body(m, tag_to_body, 0);
    auto lid_faces = faces_for_body(m, tag_to_body, 1);
    auto oring_faces = faces_for_body(m, tag_to_body, 2);
    std::vector<T6Face3D> base_top_faces;
    for (const auto& f : base_faces) {
        if (f.centroid.z > 0.0139 && f.centroid.z < 0.0141 && f.normal[2] > 0.7) {
            base_top_faces.push_back(f);
        }
    }
    std::vector<T6Face3D> lid_bottom_faces;
    for (const auto& f : lid_faces) {
        if (f.centroid.z > 0.0139 && f.centroid.z < 0.0141 && f.normal[2] < -0.7) {
            lid_bottom_faces.push_back(f);
        }
    }
    std::vector<T6Face3D> base_groove_floor_faces;
    for (const auto& f : base_faces) {
        if (f.centroid.z > 0.0125 && f.centroid.z < 0.0128 && f.normal[2] > 0.7 &&
            std::abs(centerline_sdf(f.centroid.x, f.centroid.y)) < 0.0016) {
            base_groove_floor_faces.push_back(f);
        }
    }

    const double k_tie = 1.0e11;  // N/m penalty stiffness
    int bolt_tie_nodes = 0;
    std::set<int> tied_lid_nodes;
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (body_of_node[i] != 1) continue;
        const Node& p = m.nodes[i];
        if (std::abs(p.z - 0.0140) > 5e-5) continue;
        if (!near_bolt(p.x, p.y, 0.0060)) continue;
        ProjectionResult pr;
        int fi = find_nearest_face(m, base_top_faces, p, 2.0e-4, pr);
        if (fi >= 0) {
            m.tie_constraints.push_back(make_tie(base_top_faces[fi], pr, i, -1, k_tie));
            tied_lid_nodes.insert(i);
            bolt_tie_nodes++;
        }
    }
    std::cout << "  M4 bolt patch tied lid nodes: " << bolt_tie_nodes << std::endl;

    // O-ring bonded to base groove floor and lid underside
    int oring_top_ties = 0, oring_bot_ties = 0;
    for (int i = 0; i < m.num_nodes(); ++i) {
        if (body_of_node[i] != 2) continue;
        const Node& p = m.nodes[i];
        if (std::abs(p.z - 0.0140) < 6e-5) {
            ProjectionResult pr;
            int fi = find_nearest_face(m, lid_bottom_faces, p, 2.0e-4, pr);
            if (fi >= 0) {
                m.tie_constraints.push_back(make_tie(lid_bottom_faces[fi], pr, i, -1, k_tie));
                oring_top_ties++;
            }
        }
        if (std::abs(p.z - 0.01265) < 6e-5) {
            ProjectionResult pr;
            int fi = find_nearest_face(m, base_groove_floor_faces, p, 2.0e-4, pr);
            if (fi >= 0) {
                m.tie_constraints.push_back(make_tie(base_groove_floor_faces[fi], pr, i, -1, k_tie));
                oring_bot_ties++;
            }
        }
    }
    std::cout << "  O-ring tie nodes top=" << oring_top_ties
              << " bottom=" << oring_bot_ties << std::endl;

    auto t0 = std::chrono::high_resolution_clock::now();
    auto K = fea::assemble(m, IntegrationType::FULL).to_csr();
    auto res = dynamics::modal_analysis(m, K, 6, 80, 1e-6);
    auto t1 = std::chrono::high_resolution_clock::now();
    double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    std::cout << "  modal elapsed ms " << ms << std::endl;

    // Write summary JSON
    std::ostringstream js;
    js << std::setprecision(10);
    js << "{\n";
    js << "  \"variant\": \"" << variant << "\",\n";
    js << "  \"nodes\": " << m.num_nodes() << ",\n";
    js << "  \"elements_t10\": " << m.num_tet10s() << ",\n";
    js << "  \"dof\": " << m.num_dofs() << ",\n";
    js << "  \"elapsed_ms\": " << ms << ",\n";
    js << "  \"bolt_tie_nodes\": " << bolt_tie_nodes << ",\n";
    js << "  \"oring_ties_top\": " << oring_top_ties << ",\n";
    js << "  \"oring_ties_bottom\": " << oring_bot_ties << ",\n";
    js << "  \"frequencies_hz\": [";
    for (int i = 0; i < res.num_modes; ++i) {
        js << res.frequencies_hz[i] << (i + 1 < res.num_modes ? ", " : "");
    }
    js << "],\n";
    js << "  \"f1_above_100hz\": " << (res.frequencies_hz[0] > 100.0 ? "true" : "false") << "\n";
    js << "}\n";
    std::ofstream fout(out_dir + "/modal_" + variant + ".json");
    fout << js.str();

    // Write mode shapes (first 3) as CSV for plotting
    std::ofstream mf(out_dir + "/modes_" + variant + ".csv");
    mf << "x,y,z,body,m1x,m1y,m1z,m2x,m2y,m2z,m3x,m3y,m3z\n";
    mf << std::setprecision(7);
    for (int i = 0; i < m.num_nodes(); ++i) {
        const Node& p = m.nodes[i];
        mf << p.x << "," << p.y << "," << p.z << "," << body_of_node[i];
        for (int mode = 0; mode < 3 && mode < res.num_modes; ++mode) {
            const auto& phi = res.mode_shapes[mode];
            mf << "," << phi[m.dof_index(i, 0)] << "," << phi[m.dof_index(i, 1)] << ","
               << phi[m.dof_index(i, 2)];
        }
        mf << "\n";
    }
    // Write triangulated top-facing lid surface faces for clean contour plots
    {
        std::ofstream tf(out_dir + "/lid_tris_" + variant + ".csv");
        tf << "n0,n1,n2\n";
        for (const auto& f : lid_faces) {
            if (f.normal[2] < 0.5) continue;
            const auto& n = f.n;
            int tris[4][3] = {
                {n[0], n[3], n[5]},
                {n[3], n[1], n[4]},
                {n[5], n[4], n[2]},
                {n[3], n[4], n[5]}
            };
            for (auto& t : tris) tf << t[0] << "," << t[1] << "," << t[2] << "\n";
        }
    }
    std::cout << "  wrote modal summary and mode shapes to " << out_dir << std::endl;
    return 0;
}

// --------------------------------------------------------------------------
// Proof-pressure static driver (V3 base + lid)
// --------------------------------------------------------------------------
struct ProofResult {
    double pressure_pa = 0.0;
    double max_lid_uz_m = 0.0;
    double min_lid_uz_m = 0.0;
    double max_lid_bowing_m = 0.0;
    double max_pin_opening_m = 0.0;
    double max_land_opening_m = 0.0;
    double max_oring_land_opening_m = 0.0;
    double mean_oring_land_opening_m = 0.0;
    double peak_fillet_vm_pa = 0.0;
    double peak_overall_vm_pa = 0.0;
    double fillet_loc[3] = {0, 0, 0};
    double overall_loc[3] = {0, 0, 0};
    double fz_lid_neumann_n = 0.0;
    int active_contacts = 0;
    int opened_contacts = 0;
    int contact_candidates = 0;
    int active_set_iters = 0;
    double solve_elapsed_ms = 0.0;
    double sum_applied_fx_n = 0.0;
    double sum_applied_fy_n = 0.0;
    double sum_applied_fz_n = 0.0;
    double sum_reaction_fx_n = 0.0;
    double sum_reaction_fy_n = 0.0;
    double sum_reaction_fz_n = 0.0;
    double force_equilibrium_error_pct = 0.0;
};

int run_proof(const std::string& mesh_path, const std::string& out_dir) {
    std::filesystem::create_directories(out_dir);
    Mesh base_mesh = gmsh_io::load_msh(mesh_path);
    compact_and_scale(base_mesh);
    std::vector<int> body_of_node;
    std::map<int, int> tag_to_body;
    std::map<int, std::vector<int>> tag_faces;
    assign_bodies_and_materials(base_mesh, body_of_node, tag_to_body, tag_faces);
    std::cout << "Proof V3: nodes=" << base_mesh.num_nodes()
              << " T10=" << base_mesh.num_tet10s() << " dof=" << base_mesh.num_dofs() << std::endl;

    fix_lugs(base_mesh, body_of_node);

    auto base_faces = faces_for_body(base_mesh, tag_to_body, 0);
    auto lid_faces = faces_for_body(base_mesh, tag_to_body, 1);
    std::vector<T6Face3D> base_top_faces;
    for (const auto& f : base_faces) {
        if (f.centroid.z > 0.0139 && f.centroid.z < 0.0141 && f.normal[2] > 0.7) {
            base_top_faces.push_back(f);
        }
    }

    const double k_tie = 1.0e11;
    const double k_contact = 1.0e10;
    std::vector<TieConstraint> bolt_ties;
    std::set<int> used_lid;
    for (int i = 0; i < base_mesh.num_nodes(); ++i) {
        if (body_of_node[i] != 1) continue;
        const Node& p = base_mesh.nodes[i];
        if (std::abs(p.z - 0.0140) > 5e-5) continue;
        if (!near_bolt(p.x, p.y, 0.0060)) continue;
        ProjectionResult pr;
        int fi = find_nearest_face(base_mesh, base_top_faces, p, 2.0e-4, pr);
        if (fi >= 0) {
            bolt_ties.push_back(make_tie(base_top_faces[fi], pr, i, -1, k_tie));
            used_lid.insert(i);
        }
    }
    std::cout << "  bolt tie nodes: " << bolt_ties.size() << std::endl;

    // Contact candidates: lid underside nodes at z=14 projecting onto base top faces
    std::vector<ContactPair> contacts;
    for (int i = 0; i < base_mesh.num_nodes(); ++i) {
        if (body_of_node[i] != 1) continue;
        if (used_lid.count(i)) continue;
        const Node& p = base_mesh.nodes[i];
        if (std::abs(p.z - 0.0140) > 5e-5) continue;
        ProjectionResult pr;
        int fi = find_nearest_face(base_mesh, base_top_faces, p, 1.6e-4, pr);
        if (fi >= 0) {
            ContactPair cp;
            cp.slave = i;
            cp.x = p.x; cp.y = p.y;
            for (int k = 0; k < 6; ++k) {
                cp.masters.push_back(base_top_faces[fi].n[k]);
                cp.weights.push_back(pr.weights[k]);
            }
            contacts.push_back(cp);
        }
    }
    std::cout << "  contact candidate pairs: " << contacts.size() << std::endl;

    // Wetted faces on base and lid
    std::vector<std::vector<int>> wetted_faces;
    double wetted_area = 0.0;
    for (const auto& f : base_faces) {
        bool wet = false;
        double z = f.centroid.z;
        if (z > 0.00295 && z < 0.01399 && cavity_sdf_m(f.centroid.x, f.centroid.y) <= 8e-5) {
            wet = true;
        }
        // port bore cylinders
        if (!wet) {
            double x = f.centroid.x, y = f.centroid.y, zz = f.centroid.z;
            if (x < -0.060 && x > -0.0985) {
                double r = std::hypot(y + 0.035, zz - 0.00725);
                if (std::abs(r - 0.0030) < 0.00018) wet = true;
            }
            if (x > 0.060 && x < 0.0985) {
                double r = std::hypot(y - 0.035, zz - 0.00725);
                if (std::abs(r - 0.0030) < 0.00018) wet = true;
            }
        }
        if (wet) {
            wetted_faces.emplace_back(f.n.begin(), f.n.end());
            wetted_area += f.area;
        }
    }
    for (const auto& f : lid_faces) {
        bool wet = false;
        if (std::abs(f.centroid.z - 0.0140) < 6e-5 && f.normal[2] < -0.5 &&
            cavity_sdf_m(f.centroid.x, f.centroid.y) <= 8e-5) {
            bool on_pin = false;
            for (const auto& pc : PIN_XY) {
                if (std::hypot(f.centroid.x - pc.first, f.centroid.y - pc.second) < 0.00205) {
                    on_pin = true; break;
                }
            }
            wet = !on_pin;
        }
        if (wet) {
            wetted_faces.emplace_back(f.n.begin(), f.n.end());
            wetted_area += f.area;
        }
    }
    std::cout << "  wetted faces: " << wetted_faces.size()
              << " area=" << wetted_area * 1e4 << " cm^2" << std::endl;

    std::vector<ProofResult> results;
    for (double pressure : {300000.0, 600000.0}) {
        Mesh m = base_mesh;
        m.neumann.clear();
        // pressure nodal loads
        loads_3d::apply_surface_pressure(
            m, wetted_faces,
            std::function<double(const Node&, const std::array<double, 3>&)>(
                [pressure](const Node&, const std::array<double, 3>&) { return pressure; }),
            true);
        double fz_lid = 0.0;
        for (const auto& bc : m.neumann) {
            if (bc.dof == 2 && body_of_node[bc.node] == 1) fz_lid += bc.value;
        }
        std::vector<bool> active(contacts.size(), false);
        std::vector<double> rel_disp(contacts.size(), 0.0);
        fea::SolveResult last;
        int iters = 0;
        for (int it = 0; it < 4; ++it) {
            iters = it + 1;
            m.tie_constraints = bolt_ties;
            int nactive = 0;
            for (size_t c = 0; c < contacts.size(); ++c) {
                if (!active[c]) continue;
                nactive++;
                TieConstraint tc;
                tc.slave_node = contacts[c].slave;
                tc.master_nodes = contacts[c].masters;
                tc.weights = contacts[c].weights;
                tc.comp = 2;  // z normal only
                tc.k = k_contact;
                m.tie_constraints.push_back(std::move(tc));
            }
            fea::SolverConfig cfg;
            cfg.solver = LinearSolverType::EIGEN_LDLT;
            cfg.bc_mode = BCEnforcement::ELIMINATION;
            cfg.integration = IntegrationType::FULL;
            cfg.verbose = false;
            auto t0 = std::chrono::high_resolution_clock::now();
            last = fea::solve(m, cfg);
            auto t1 = std::chrono::high_resolution_clock::now();
            std::cout << "  p=" << pressure / 1e3 << " kPa iter " << it
                      << " active=" << nactive
                      << " solve_ms=" << std::chrono::duration<double, std::milli>(t1 - t0).count()
                      << std::endl;
            bool changed = false;
            int opened = 0;
            double dmin = 1e30, dmax = -1e30;
            for (size_t c = 0; c < contacts.size(); ++c) {
                const auto& cp = contacts[c];
                double us = last.displacement[m.dof_index(cp.slave, 2)];
                double um = 0.0;
                for (size_t k = 0; k < cp.masters.size(); ++k) {
                    um += cp.weights[k] * last.displacement[m.dof_index(cp.masters[k], 2)];
                }
                double d = us - um;  // positive = lid opens relative to base
                rel_disp[c] = d;
                dmin = std::min(dmin, d);
                dmax = std::max(dmax, d);
                bool should_active = (d < -5.0e-5);
                if (should_active != active[c]) changed = true;
                active[c] = should_active;
                if (d > 0.0) opened++;
            }
            std::cout << "    rel_disp range [" << dmin << ", " << dmax << "] opened=" << opened << std::endl;
            if (!changed) break;
        }
        // Final metrics
        ProofResult pr;
        pr.pressure_pa = pressure;
        pr.contact_candidates = static_cast<int>(contacts.size());
        pr.active_set_iters = iters;
        pr.fz_lid_neumann_n = fz_lid;
        int active_cnt = 0, opened_cnt = 0;
        double pin_open = -1e30, land_open = -1e30, oring_open = -1e30;
        double oring_sum = 0.0; int oring_cnt = 0;
        for (size_t c = 0; c < contacts.size(); ++c) {
            const auto& cp = contacts[c];
            double d = rel_disp[c];
            if (active[c]) active_cnt++;
            if (d > 0.0) opened_cnt++;
            if (d > pin_open) {
                double best = 1e9;
                for (const auto& pc : PIN_XY) best = std::min(best, std::hypot(cp.x - pc.first, cp.y - pc.second));
                if (best < 0.0022) pin_open = std::max(pin_open, d);
            }
            if (std::abs(centerline_sdf(cp.x, cp.y)) < 0.0030) {
                oring_open = std::max(oring_open, d);
                oring_sum += d; oring_cnt++;
            }
            if (!active[c]) {
                // opening among non-contact land/interface
                if (d > land_open) land_open = d;
            } else {
                if (d > land_open) land_open = d;
            }
        }
        if (pin_open < -1e29) pin_open = 0.0;
        pr.active_contacts = active_cnt;
        pr.opened_contacts = opened_cnt;
        pr.max_pin_opening_m = pin_open;
        pr.max_land_opening_m = land_open;
        pr.max_oring_land_opening_m = (oring_open < -1e29) ? 0.0 : oring_open;
        pr.mean_oring_land_opening_m = oring_cnt > 0 ? oring_sum / oring_cnt : 0.0;

        // Lid vertical displacement and bowing
        double uzmax = -1e30, uzmin = 1e30;
        for (int i = 0; i < m.num_nodes(); ++i) {
            if (body_of_node[i] != 1) continue;
            double uz = last.displacement[m.dof_index(i, 2)];
            uzmax = std::max(uzmax, uz);
            uzmin = std::min(uzmin, uz);
        }
        pr.max_lid_uz_m = uzmax;
        pr.min_lid_uz_m = uzmin;
        pr.max_lid_bowing_m = std::max(std::abs(uzmax), std::abs(uzmin));

        // Stresses: peak at R0.4 O-ring gland fillet region and overall
        double vm_fillet = 0.0, vm_overall = 0.0;
        Node loc_f{0,0,0}, loc_o{0,0,0};
        for (int e = 0; e < static_cast<int>(last.stresses.size()) && e < m.num_tet10s(); ++e) {
            const auto& el = m.tet10_elements[e];
            Node c{0,0,0};
            for (int k = 0; k < 10; ++k) {
                // centroid of corners only
                if (k < 4) {
                    c.x += 0.25 * m.nodes[el[k]].x;
                    c.y += 0.25 * m.nodes[el[k]].y;
                    c.z += 0.25 * m.nodes[el[k]].z;
                }
            }
            double vm = last.stresses[e].von_mises;
            if (vm > vm_overall) { vm_overall = vm; loc_o = c; }
            bool touches_fillet = false;
            for (int k = 0; k < 10; ++k) {
                const Node& q = m.nodes[el[k]];
                if (q.z > 0.01245 && q.z < 0.01325) {
                    double sd = std::abs(centerline_sdf(q.x, q.y));
                    if (sd > 0.00050 && sd < 0.00135) { touches_fillet = true; break; }
                }
            }
            if (touches_fillet && vm > vm_fillet) { vm_fillet = vm; loc_f = c; }
        }
        pr.peak_fillet_vm_pa = vm_fillet;
        pr.peak_overall_vm_pa = vm_overall;
        pr.fillet_loc[0] = loc_f.x; pr.fillet_loc[1] = loc_f.y; pr.fillet_loc[2] = loc_f.z;
        pr.overall_loc[0] = loc_o.x; pr.overall_loc[1] = loc_o.y; pr.overall_loc[2] = loc_o.z;

        // Global force equilibrium check: K_full * u - f_ext summed over constrained DOFs
        {
            auto Kfull = fea::assemble(m, IntegrationType::FULL).to_csr();
            auto fext = fea::build_rhs(m);
            int nd = m.num_dofs();
            std::vector<double> ku(nd, 0.0);
            for (int r = 0; r < nd; ++r) {
                double sum = 0.0;
                for (int k = Kfull.row_ptr[r]; k < Kfull.row_ptr[r + 1]; ++k) {
                    sum += Kfull.values[k] * last.displacement[Kfull.col_ind[k]];
                }
                ku[r] = sum;
            }
            std::vector<bool> constrained(nd, false);
            for (const auto& bc : m.dirichlet) constrained[m.dof_index(bc.node, bc.dof)] = true;
            for (int r = 0; r < nd; ++r) {
                double fcomp = fext[r];
                int comp = r % 3;
                if (comp == 0) pr.sum_applied_fx_n += fcomp;
                else if (comp == 1) pr.sum_applied_fy_n += fcomp;
                else pr.sum_applied_fz_n += fcomp;
                if (constrained[r]) {
                    double R = ku[r] - fcomp;
                    if (comp == 0) pr.sum_reaction_fx_n += R;
                    else if (comp == 1) pr.sum_reaction_fy_n += R;
                    else pr.sum_reaction_fz_n += R;
                }
            }
            double ex = pr.sum_reaction_fx_n + pr.sum_applied_fx_n;
            double ey = pr.sum_reaction_fy_n + pr.sum_applied_fy_n;
            double ez = pr.sum_reaction_fz_n + pr.sum_applied_fz_n;
            double enorm = std::sqrt(ex*ex + ey*ey + ez*ez);
            double fapp = std::sqrt(pr.sum_applied_fx_n*pr.sum_applied_fx_n +
                                    pr.sum_applied_fy_n*pr.sum_applied_fy_n +
                                    pr.sum_applied_fz_n*pr.sum_applied_fz_n);
            double rnorm = std::sqrt(pr.sum_reaction_fx_n*pr.sum_reaction_fx_n +
                                     pr.sum_reaction_fy_n*pr.sum_reaction_fy_n +
                                     pr.sum_reaction_fz_n*pr.sum_reaction_fz_n);
            double denom = std::max({fapp, rnorm, 1e-9});
            pr.force_equilibrium_error_pct = enorm / denom * 100.0;
            std::cout << "    applied Fz=" << pr.sum_applied_fz_n
                      << " N, reaction Fz=" << pr.sum_reaction_fz_n
                      << " N, equilibrium error=" << pr.force_equilibrium_error_pct << " %" << std::endl;
        }
        results.push_back(pr);
    }

    std::ostringstream js;
    js << std::setprecision(10);
    js << "{\n  \"variant\": \"v3_pinfin\",\n";
    js << "  \"nodes\": " << base_mesh.num_nodes() << ",\n";
    js << "  \"elements_t10\": " << base_mesh.num_tet10s() << ",\n";
    js << "  \"dof\": " << base_mesh.num_dofs() << ",\n";
    js << "  \"bolt_tie_nodes\": " << bolt_ties.size() << ",\n";
    js << "  \"wetted_faces\": " << wetted_faces.size() << ",\n";
    js << "  \"wetted_area_m2\": " << wetted_area << ",\n";
    js << "  \"contact_candidates\": " << contacts.size() << ",\n";
    js << "  \"cases\": [\n";
    for (size_t i = 0; i < results.size(); ++i) {
        const auto& r = results[i];
        js << "    {\n";
        js << "      \"pressure_pa\": " << r.pressure_pa << ",\n";
        js << "      \"fz_lid_neumann_n\": " << r.fz_lid_neumann_n << ",\n";
        js << "      \"active_contacts\": " << r.active_contacts << ",\n";
        js << "      \"opened_contacts\": " << r.opened_contacts << ",\n";
        js << "      \"active_set_iters\": " << r.active_set_iters << ",\n";
        js << "      \"max_lid_uz_m\": " << r.max_lid_uz_m << ",\n";
        js << "      \"min_lid_uz_m\": " << r.min_lid_uz_m << ",\n";
        js << "      \"max_lid_bowing_m\": " << r.max_lid_bowing_m << ",\n";
        js << "      \"max_pin_opening_m\": " << r.max_pin_opening_m << ",\n";
        js << "      \"max_land_opening_m\": " << r.max_land_opening_m << ",\n";
        js << "      \"max_oring_land_opening_m\": " << r.max_oring_land_opening_m << ",\n";
        js << "      \"mean_oring_land_opening_m\": " << r.mean_oring_land_opening_m << ",\n";
        js << "      \"peak_fillet_vm_pa\": " << r.peak_fillet_vm_pa << ",\n";
        js << "      \"fillet_loc_m\": [" << r.fillet_loc[0] << ", " << r.fillet_loc[1] << ", " << r.fillet_loc[2] << "],\n";
        js << "      \"peak_overall_vm_pa\": " << r.peak_overall_vm_pa << ",\n";
        js << "      \"overall_loc_m\": [" << r.overall_loc[0] << ", " << r.overall_loc[1] << ", " << r.overall_loc[2] << "],\n";
        js << "      \"sum_applied_fx_n\": " << r.sum_applied_fx_n << ",\n";
        js << "      \"sum_applied_fy_n\": " << r.sum_applied_fy_n << ",\n";
        js << "      \"sum_applied_fz_n\": " << r.sum_applied_fz_n << ",\n";
        js << "      \"sum_reaction_fx_n\": " << r.sum_reaction_fx_n << ",\n";
        js << "      \"sum_reaction_fy_n\": " << r.sum_reaction_fy_n << ",\n";
        js << "      \"sum_reaction_fz_n\": " << r.sum_reaction_fz_n << ",\n";
        js << "      \"force_equilibrium_error_pct\": " << r.force_equilibrium_error_pct << "\n";
        js << "    }" << (i + 1 < results.size() ? "," : "") << "\n";
    }
    js << "  ]\n}\n";
    std::ofstream fout(out_dir + "/proof_v3.json");
    fout << js.str();
    std::cout << "  wrote " << out_dir << "/proof_v3.json" << std::endl;
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "usage: FEA_ColdPlate modal <mesh.msh> <variant> <outdir>\n"
                  << "       FEA_ColdPlate proof <mesh.msh> <outdir>\n";
        return 2;
    }
    std::string mode = argv[1];
    if (mode == "modal" && argc >= 5) {
        return run_modal(argv[2], argv[3], argv[4]);
    }
    if (mode == "proof" && argc >= 4) {
        return run_proof(argv[2], argv[3]);
    }
    std::cerr << "bad arguments\n";
    return 2;
}
