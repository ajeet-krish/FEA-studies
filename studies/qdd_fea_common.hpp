#pragma once
#include "fea.hpp"
#include "gmsh_io.hpp"
#include "loads_3d.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <vector>
#include <set>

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


struct EquilibriumResult {
    double applied_force_n = 0.0;
    double applied_moment_nm = 0.0;
    double force_residual = 0.0;
    double moment_residual = 0.0;
    double sum_fx = 0.0, sum_fy = 0.0, sum_fz = 0.0;
    double sum_mx = 0.0, sum_my = 0.0, sum_mz = 0.0;
};

inline std::array<double,3> cross3(const Node& r, const std::array<double,3>& f) {
    return { r.y*f[2] - r.z*f[1], r.z*f[0] - r.x*f[2], r.x*f[1] - r.y*f[0] };
}

inline EquilibriumResult check_equilibrium(const Mesh& m, const std::vector<double>& u) {
    const int dim = m.effective_dim();
    const int nn = m.num_nodes();
    std::vector<std::array<double,3>> f_int(nn, {0.0,0.0,0.0});
    for (int e = 0; e < m.num_tet10s(); ++e) {
        const auto& el = m.tet10_elements[e];
        std::array<Node,10> en;
        for (int k = 0; k < 10; ++k) en[k] = m.nodes[el[k]];
        auto Ke = elements::T10Element::stiffness(en, m.material_for_element(e));
        auto dofs = elements::T10Element::dof_indices(el);
        std::array<double,30> ue{};
        for (int i = 0; i < 30; ++i) ue[i] = u[dofs[i]];
        for (int i = 0; i < 30; ++i) {
            double s = 0.0;
            for (int j = 0; j < 30; ++j) s += Ke[i][j] * ue[j];
            int node = el[i / 3];
            int comp = i % 3;
            f_int[node][comp] += s;
        }
    }
    for (int e = 0; e < m.num_tris(); ++e) {
        const auto& el = m.tri_elements[e];
        std::array<Node,3> en;
        for (int k = 0; k < 3; ++k) en[k] = m.nodes[el[k]];
        auto Ke = elements::T3Element::stiffness(en, m.mat, m.plane);
        auto dofs = elements::T3Element::dof_indices(el);
        std::array<double,6> ue{};
        for (int i = 0; i < 6; ++i) ue[i] = u[dofs[i]];
        for (int i = 0; i < 6; ++i) {
            double s = 0.0;
            for (int j = 0; j < 6; ++j) s += Ke[i][j] * ue[j];
            int node = el[i / 2];
            int comp = i % 2;
            f_int[node][comp] += s;
        }
    }
    std::vector<std::array<double,3>> f_ext(nn, {0.0,0.0,0.0});
    for (const auto& bc : m.neumann) {
        if (bc.node >= 0 && bc.node < nn && bc.dof >= 0 && bc.dof < dim)
            f_ext[bc.node][bc.dof] += bc.value;
    }
    std::set<std::pair<int,int>> constrained;
    for (const auto& bc : m.dirichlet) {
        if (bc.node >= 0 && bc.node < nn && bc.dof >= 0 && bc.dof < dim)
            constrained.insert({bc.node, bc.dof});
    }
    EquilibriumResult r;
    std::array<double,3> Fapp{0,0,0}, Mapp{0,0,0}, Rsum{0,0,0}, Rmom{0,0,0};
    for (int i = 0; i < nn; ++i) {
        Fapp[0] += f_ext[i][0]; Fapp[1] += f_ext[i][1]; Fapp[2] += f_ext[i][2];
        auto mm = cross3(m.nodes[i], f_ext[i]);
        Mapp[0] += mm[0]; Mapp[1] += mm[1]; Mapp[2] += mm[2];
    }
    for (const auto& pr : constrained) {
        int i = pr.first, c = pr.second;
        double reac = f_int[i][c] - f_ext[i][c];
        std::array<double,3> rv{0,0,0}; rv[c] = reac;
        Rsum[c] += reac;
        auto mm = cross3(m.nodes[i], rv);
        Rmom[0] += mm[0]; Rmom[1] += mm[1]; Rmom[2] += mm[2];
    }
    std::array<double,3> fres{Fapp[0]+Rsum[0], Fapp[1]+Rsum[1], Fapp[2]+Rsum[2]};
    std::array<double,3> mres{Mapp[0]+Rmom[0], Mapp[1]+Rmom[1], Mapp[2]+Rmom[2]};
    double fapp_norm = std::sqrt(Fapp[0]*Fapp[0]+Fapp[1]*Fapp[1]+Fapp[2]*Fapp[2]);
    double mapp_norm = std::sqrt(Mapp[0]*Mapp[0]+Mapp[1]*Mapp[1]+Mapp[2]*Mapp[2]);
    double fres_norm = std::sqrt(fres[0]*fres[0]+fres[1]*fres[1]+fres[2]*fres[2]);
    double mres_norm = std::sqrt(mres[0]*mres[0]+mres[1]*mres[1]+mres[2]*mres[2]);
    r.applied_force_n = fapp_norm;
    r.applied_moment_nm = mapp_norm;
    r.force_residual = fres_norm / std::max(fapp_norm, 1e-9);
    r.moment_residual = mres_norm / std::max(mapp_norm, 1e-9);
    r.sum_fx=fres[0]; r.sum_fy=fres[1]; r.sum_fz=fres[2];
    r.sum_mx=mres[0]; r.sum_my=mres[1]; r.sum_mz=mres[2];
    return r;
}

}  // namespace qdd
