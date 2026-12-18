#pragma once
#include "fea_types.hpp"
#include "loads_3d.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <vector>

// ==========================================================================
// 3D T6 INTERFACE UTILITIES
// Boundary face extraction from T10 elements, Gauss-Newton projection of a
// slave node onto a T6 master face, and penalty tie/contact constraint helpers.
// ==========================================================================

namespace interface_3d {

struct T6Face3D {
    std::array<int, 6> n{};       // T6 order: c0,c1,c2, m01,m12,m20
    Node centroid{0.0, 0.0, 0.0};
    std::array<double, 3> normal{0.0, 0.0, 1.0};
    double area = 0.0;
    std::array<double, 3> bmin{0.0, 0.0, 0.0};
    std::array<double, 3> bmax{0.0, 0.0, 0.0};
    int owner_entity = 0;
};

struct ProjectionResult {
    bool ok = false;
    double u = 0.0;
    double v = 0.0;
    double dist = 1e30;
    std::array<double, 6> weights{};
};

inline int edge_mid_index(int a, int b) {
    if (a > b) std::swap(a, b);
    if (a == 0 && b == 1) return 4;
    if (a == 1 && b == 2) return 5;
    if (a == 0 && b == 2) return 6;
    if (a == 0 && b == 3) return 7;
    if (a == 1 && b == 3) return 8;
    if (a == 2 && b == 3) return 9;
    return -1;
}

inline std::vector<T6Face3D> extract_boundary_faces_t10(const Mesh& m,
                                                        int entity_filter = -1) {
    struct FaceKey {
        int a, b, c;
        bool operator<(const FaceKey& o) const {
            if (a != o.a) return a < o.a;
            if (b != o.b) return b < o.b;
            return c < o.c;
        }
    };
    struct FaceRef {
        int elem;
        int corner[3];
        int mid[3];
    };
    std::map<FaceKey, int> count;
    std::map<FaceKey, FaceRef> first;

    const int tet_faces[4][3] = {
        {1, 2, 3}, {0, 2, 3}, {0, 1, 3}, {0, 1, 2}
    };
    const int ne = m.num_tet10s();
    for (int e = 0; e < ne; ++e) {
        const auto& el = m.tet10_elements[e];
        for (int f = 0; f < 4; ++f) {
            int c0 = el[tet_faces[f][0]];
            int c1 = el[tet_faces[f][1]];
            int c2 = el[tet_faces[f][2]];
            int m01 = el[edge_mid_index(tet_faces[f][0], tet_faces[f][1])];
            int m12 = el[edge_mid_index(tet_faces[f][1], tet_faces[f][2])];
            int m20 = el[edge_mid_index(tet_faces[f][2], tet_faces[f][0])];
            FaceKey key{c0, c1, c2};
            std::array<int, 3> srt{c0, c1, c2};
            std::sort(srt.begin(), srt.end());
            key = {srt[0], srt[1], srt[2]};
            count[key] += 1;
            if (count[key] == 1) {
                FaceRef ref;
                ref.elem = e;
                ref.corner[0] = c0; ref.corner[1] = c1; ref.corner[2] = c2;
                ref.mid[0] = m01; ref.mid[1] = m12; ref.mid[2] = m20;
                first[key] = ref;
            }
        }
    }

    std::vector<T6Face3D> faces;
    for (const auto& kv : count) {
        if (kv.second != 1) continue;
        const FaceRef& ref = first[kv.first];
        int ent = (ref.elem < static_cast<int>(m.element_entity_tags.size()))
                      ? m.element_entity_tags[ref.elem]
                      : 0;
        if (entity_filter >= 0 && ent != entity_filter) continue;

        const auto& el = m.tet10_elements[ref.elem];
        Node tc{0.0, 0.0, 0.0};
        for (int k = 0; k < 4; ++k) {
            tc.x += 0.25 * m.nodes[el[k]].x;
            tc.y += 0.25 * m.nodes[el[k]].y;
            tc.z += 0.25 * m.nodes[el[k]].z;
        }
        T6Face3D face;
        face.owner_entity = ent;
        for (int k = 0; k < 3; ++k) face.n[k] = ref.corner[k];
        for (int k = 0; k < 3; ++k) face.n[3 + k] = ref.mid[k];

        auto compute_geom = [&](T6Face3D& f, Node& c, std::array<double, 3>& nsum) {
            double gu[6], gv[6], gw[6];
            loads_3d::TriGauss6::points(gu, gv, gw);
            std::vector<double> N;
            c = {0.0, 0.0, 0.0};
            double area = 0.0;
            nsum = {0.0, 0.0, 0.0};
            std::vector<int> fv(f.n.begin(), f.n.end());
            for (int g = 0; g < loads_3d::TriGauss6::NGP; ++g) {
                Node pos;
                std::array<double, 3> nhat;
                double jac = 0.0;
                loads_3d::eval_face_geometry(m, fv, gu[g], gv[g], N, pos, nhat, jac);
                double w = jac * gw[g];
                area += w;
                c.x += pos.x * w; c.y += pos.y * w; c.z += pos.z * w;
                nsum[0] += nhat[0] * w; nsum[1] += nhat[1] * w; nsum[2] += nhat[2] * w;
            }
            if (area > 1e-18) { c.x /= area; c.y /= area; c.z /= area; }
            double nn = std::sqrt(nsum[0]*nsum[0] + nsum[1]*nsum[1] + nsum[2]*nsum[2]);
            if (nn > 1e-18) { nsum[0] /= nn; nsum[1] /= nn; nsum[2] /= nn; }
            return area;
        };
        Node c;
        std::array<double, 3> nhat{};
        face.area = compute_geom(face, c, nhat);
        double dot = nhat[0] * (c.x - tc.x) + nhat[1] * (c.y - tc.y) + nhat[2] * (c.z - tc.z);
        if (dot < 0.0) {
            // flip orientation: [c0,c2,c1,m20,m12,m01]
            std::array<int, 6> old = face.n;
            face.n = {old[0], old[2], old[1], old[5], old[4], old[3]};
            face.area = compute_geom(face, c, nhat);
        }
        face.centroid = c;
        face.normal = nhat;
        face.bmin = {1e30, 1e30, 1e30};
        face.bmax = {-1e30, -1e30, -1e30};
        for (int k = 0; k < 6; ++k) {
            const Node& p = m.nodes[face.n[k]];
            face.bmin[0] = std::min(face.bmin[0], p.x);
            face.bmin[1] = std::min(face.bmin[1], p.y);
            face.bmin[2] = std::min(face.bmin[2], p.z);
            face.bmax[0] = std::max(face.bmax[0], p.x);
            face.bmax[1] = std::max(face.bmax[1], p.y);
            face.bmax[2] = std::max(face.bmax[2], p.z);
        }
        faces.push_back(face);
    }
    return faces;
}

inline ProjectionResult project_to_t6_face(const Mesh& m, const T6Face3D& face,
                                           const Node& p) {
    ProjectionResult res;
    double u = 1.0 / 3.0;
    double v = 1.0 / 3.0;
    double N[6], dNdu[6], dNdv[6];
    for (int it = 0; it < 15; ++it) {
        loads_3d::T6Face::shape_funcs(u, v, N);
        loads_3d::T6Face::shape_derivs(u, v, dNdu, dNdv);
        Node S{0.0, 0.0, 0.0}, Su{0.0, 0.0, 0.0}, Sv{0.0, 0.0, 0.0};
        for (int i = 0; i < 6; ++i) {
            const Node& q = m.nodes[face.n[i]];
            S.x += N[i] * q.x; S.y += N[i] * q.y; S.z += N[i] * q.z;
            Su.x += dNdu[i] * q.x; Su.y += dNdu[i] * q.y; Su.z += dNdu[i] * q.z;
            Sv.x += dNdv[i] * q.x; Sv.y += dNdv[i] * q.y; Sv.z += dNdv[i] * q.z;
        }
        Node r{p.x - S.x, p.y - S.y, p.z - S.z};
        double a = Su.x*Su.x + Su.y*Su.y + Su.z*Su.z;
        double b = Su.x*Sv.x + Su.y*Sv.y + Su.z*Sv.z;
        double c = Sv.x*Sv.x + Sv.y*Sv.y + Sv.z*Sv.z;
        double r1 = Su.x*r.x + Su.y*r.y + Su.z*r.z;
        double r2 = Sv.x*r.x + Sv.y*r.y + Sv.z*r.z;
        double det = a * c - b * b;
        if (std::abs(det) < 1e-24) break;
        double du = (c * r1 - b * r2) / det;
        double dv = (a * r2 - b * r1) / det;
        u += du;
        v += dv;
        if (std::abs(du) + std::abs(dv) < 1e-11) break;
    }
    loads_3d::T6Face::shape_funcs(u, v, N);
    Node S{0.0, 0.0, 0.0};
    for (int i = 0; i < 6; ++i) {
        const Node& q = m.nodes[face.n[i]];
        S.x += N[i] * q.x; S.y += N[i] * q.y; S.z += N[i] * q.z;
    }
    double dx = S.x - p.x, dy = S.y - p.y, dz = S.z - p.z;
    res.dist = std::sqrt(dx * dx + dy * dy + dz * dz);
    res.u = u;
    res.v = v;
    for (int i = 0; i < 6; ++i) res.weights[i] = N[i];
    res.ok = (u > -0.02 && v > -0.02 && (u + v) < 1.02);
    return res;
}

inline int find_nearest_face(const Mesh& m, const std::vector<T6Face3D>& faces,
                             const Node& p, double max_dist, ProjectionResult& best) {
    int best_idx = -1;
    best.dist = max_dist;
    best.ok = false;
    for (size_t i = 0; i < faces.size(); ++i) {
        const auto& f = faces[i];
        if (p.x < f.bmin[0] - max_dist || p.x > f.bmax[0] + max_dist ||
            p.y < f.bmin[1] - max_dist || p.y > f.bmax[1] + max_dist ||
            p.z < f.bmin[2] - max_dist || p.z > f.bmax[2] + max_dist) {
            continue;
        }
        Node c = f.centroid;
        double rough = std::sqrt((c.x - p.x) * (c.x - p.x) +
                                 (c.y - p.y) * (c.y - p.y) +
                                 (c.z - p.z) * (c.z - p.z));
        if (rough > best.dist + 1.5 && best_idx >= 0) continue;
        ProjectionResult pr = project_to_t6_face(m, f, p);
        if (pr.ok && pr.dist < best.dist) {
            best = pr;
            best_idx = static_cast<int>(i);
        }
    }
    return best_idx;
}

inline TieConstraint make_tie(const T6Face3D& face, const ProjectionResult& pr,
                              int slave_node, int comp, double k) {
    TieConstraint tc;
    tc.slave_node = slave_node;
    tc.comp = comp;
    tc.k = k;
    for (int i = 0; i < 6; ++i) {
        tc.master_nodes.push_back(face.n[i]);
        tc.weights.push_back(pr.weights[i]);
    }
    return tc;
}

// Signed distance to the rounded-rectangle cavity footprint in XY.
inline double cavity_footprint_sdf(double x, double y) {
    const double hx = 61.0, hy = 41.0, r = 2.5;
    double qx = std::abs(x) - (hx - r);
    double qy = std::abs(y) - (hy - r);
    double ax = std::max(qx, 0.0);
    double ay = std::max(qy, 0.0);
    double outside = std::sqrt(ax * ax + ay * ay);
    double inside = std::min(std::max(qx, qy), 0.0);
    return outside + inside - r;
}

}  // namespace interface_3d
