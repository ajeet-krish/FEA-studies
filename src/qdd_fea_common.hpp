#pragma once
#include "fea.hpp"
#include "gmsh_io.hpp"
#include "loads_3d.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <vector>

namespace qdd {

struct FaceInfo {
    std::vector<int> face;
    Node centroid;
    std::array<double, 3> normal;
    double area = 0.0;
    int owner = -1;
};

inline double face_centroid_area(const Mesh& m, const std::vector<int>& face, Node& centroid, double& area) {
    double gu[6], gv[6], gw[6];
    loads_3d::TriGauss6::points(gu, gv, gw);
    std::vector<double> N;
    area = 0.0;
    centroid = {0, 0, 0};
    for (int g = 0; g < loads_3d::TriGauss6::NGP; ++g) {
        Node pos; std::array<double, 3> nh; double ja = 0.0;
        loads_3d::eval_face_geometry(m, face, gu[g], gv[g], N, pos, nh, ja);
        double w = ja * gw[g];
        area += w;
        centroid.x += pos.x * w; centroid.y += pos.y * w; centroid.z += pos.z * w;
    }
    if (area > 0) { centroid.x /= area; centroid.y /= area; centroid.z /= area; }
    return area;
}

inline std::vector<FaceInfo> boundary_faces(Mesh& m) {
    int n_tet = m.num_tet10s();
    std::map<std::array<int, 3>, int> count;
    std::map<std::array<int, 3>, int> owner;
    const int corners[4][3] = {{0,2,1},{0,1,3},{1,2,3},{2,0,3}};
    for (int e = 0; e < n_tet; ++e) {
        const auto& el = m.tet10_elements[e];
        for (int f = 0; f < 4; ++f) {
            std::array<int, 3> key = {el[corners[f][0]], el[corners[f][1]], el[corners[f][2]]};
            std::sort(key.begin(), key.end());
            count[key] += 1;
            owner[key] = e;
        }
    }
    std::vector<FaceInfo> out;
    auto it = m.surface_sets.find("boundary_faces");
    if (it == m.surface_sets.end()) return out;
    for (auto face : it->second) {
        if (face.size() < 6) continue;
        std::array<int, 3> key = {face[0], face[1], face[2]};
        std::sort(key.begin(), key.end());
        if (count[key] != 1) continue;
        int e = owner[key];
        const auto& el = m.tet10_elements[e];
        Node tc{0,0,0};
        for (int k = 0; k < 4; ++k) {
            tc.x += 0.25 * m.nodes[el[k]].x;
            tc.y += 0.25 * m.nodes[el[k]].y;
            tc.z += 0.25 * m.nodes[el[k]].z;
        }
        Node pos; std::array<double, 3> nh; double ja = 0.0;
        std::vector<double> N;
        loads_3d::eval_face_geometry(m, face, 1.0/3.0, 1.0/3.0, N, pos, nh, ja);
        double dot = nh[0]*(pos.x - tc.x) + nh[1]*(pos.y - tc.y) + nh[2]*(pos.z - tc.z);
        if (dot < 0.0) {
            std::swap(face[1], face[2]);
            std::swap(face[3], face[5]);
            loads_3d::eval_face_geometry(m, face, 1.0/3.0, 1.0/3.0, N, pos, nh, ja);
        }
        FaceInfo fi;
        fi.face = face;
        fi.normal = nh;
        fi.area = face_centroid_area(m, face, fi.centroid, fi.area);
        fi.owner = e;
        out.push_back(fi);
    }
    return out;
}

template <typename TractionFn>
inline void apply_traction(Mesh& m, const std::vector<FaceInfo>& faces,
                           const std::vector<int>& selected, TractionFn traction,
                           double sign = 1.0) {
    double gu[6], gv[6], gw[6];
    loads_3d::TriGauss6::points(gu, gv, gw);
    std::vector<std::array<double, 3>> nodal(m.num_nodes(), {0.0, 0.0, 0.0});
    std::vector<double> N;
    for (int idx : selected) {
        const auto& fi = faces[idx];
        for (int g = 0; g < loads_3d::TriGauss6::NGP; ++g) {
            Node pos; std::array<double, 3> nh; double ja = 0.0;
            loads_3d::eval_face_geometry(m, fi.face, gu[g], gv[g], N, pos, nh, ja);
            double w = ja * gw[g];
            auto t = traction(pos, nh);
            for (size_t i = 0; i < fi.face.size(); ++i) {
                int nid = fi.face[i];
                nodal[nid][0] += sign * t[0] * N[i] * w;
                nodal[nid][1] += sign * t[1] * N[i] * w;
                nodal[nid][2] += sign * t[2] * N[i] * w;
            }
        }
    }
    for (int i = 0; i < m.num_nodes(); ++i) {
        for (int d = 0; d < 3; ++d) {
            if (std::abs(nodal[i][d]) > 1e-14) m.neumann.push_back({i, d, nodal[i][d]});
        }
    }
}

inline double total_area(const std::vector<FaceInfo>& faces, const std::vector<int>& selected) {
    double a = 0.0;
    for (int i : selected) a += faces[i].area;
    return a;
}


// Remove degenerate T10 elements (bad mid-side node placement on thin CAD
// features) and compact nodes, remapping connectivity and physical sets.
inline void clean_degenerate_tet10(Mesh& m) {
    int n_el = m.num_tet10s();
    std::vector<std::array<int,10>> keep;
    keep.reserve(n_el);
    std::vector<int> old_to_new_el(n_el, -1);
    const double a = (5.0 + 3.0 * std::sqrt(5.0)) / 20.0;
    const double b = (5.0 - std::sqrt(5.0)) / 20.0;
    const double gp[4][3] = {{b,b,b},{a,b,b},{b,a,b},{b,b,a}};
    // remap old volume element indices later
    for (int e = 0; e < n_el; ++e) {
        const auto& el = m.tet10_elements[e];
        std::array<Node, 10> en;
        for (int k = 0; k < 10; ++k) en[k] = m.nodes[el[k]];
        double min_det = 1e30;
        for (int g = 0; g < 4; ++g) {
            auto J = elements::T10Element::jacobian(en, gp[g][0], gp[g][1], gp[g][2]);
            min_det = std::min(min_det, elements::T10Element::det3(J));
        }
        auto Jc = elements::T10Element::jacobian(en, 0.25, 0.25, 0.25);
        min_det = std::min(min_det, elements::T10Element::det3(Jc));
        if (min_det > 1e-17) {
            old_to_new_el[e] = static_cast<int>(keep.size());
            keep.push_back(el);
        }
    }
    int removed = n_el - static_cast<int>(keep.size());
    if (removed <= 0) return;
    std::cout << "Cleaned " << removed << " degenerate T10 elements (kept " << keep.size() << ")\n";
    std::vector<int> old_to_new_node(m.num_nodes(), -1);
    std::vector<Node> new_nodes;
    for (const auto& el : keep) {
        for (int k = 0; k < 10; ++k) {
            int nid = el[k];
            if (old_to_new_node[nid] < 0) {
                old_to_new_node[nid] = static_cast<int>(new_nodes.size());
                new_nodes.push_back(m.nodes[nid]);
            }
        }
    }
    for (auto& el : keep) {
        for (int k = 0; k < 10; ++k) el[k] = old_to_new_node[el[k]];
    }
    m.nodes.swap(new_nodes);
    m.tet10_elements.swap(keep);
    m.element_material_ids.clear();
    for (auto& kv : m.volume_sets) {
        std::vector<int> nv;
        for (int old_e : kv.second) {
            if (old_e >= 0 && old_e < static_cast<int>(old_to_new_el.size()) && old_to_new_el[old_e] >= 0) {
                nv.push_back(old_to_new_el[old_e]);
            }
        }
        kv.second.swap(nv);
    }
    for (auto it = m.surface_sets.begin(); it != m.surface_sets.end();) {
        std::vector<std::vector<int>> nf;
        for (auto& face : it->second) {
            std::vector<int> nv;
            bool ok = true;
            for (int nid : face) {
                if (nid < 0 || nid >= static_cast<int>(old_to_new_node.size()) || old_to_new_node[nid] < 0) {
                    ok = false; break;
                }
                nv.push_back(old_to_new_node[nid]);
            }
            if (ok) nf.push_back(std::move(nv));
        }
        it->second.swap(nf);
        ++it;
    }
    m.dirichlet.clear();
    m.neumann.clear();
    m.node_sets.clear();
    m.temperature.clear();
}

}  // namespace qdd
