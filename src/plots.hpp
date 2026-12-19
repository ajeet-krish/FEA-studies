#pragma once
#include "job.hpp"
#include "png.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <vector>

// ==========================================================================
// STANDARD ENGINEERING PLOTS -- built-in rasteriser, no external runtime
// ==========================================================================

namespace plots {

namespace fs = std::filesystem;

struct Manifest {
    json::Value generated = json::Value::array();
    json::Value recommended = json::Value::array();
    std::vector<std::string> files;
};

inline std::string fmt(double v) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.4E", v);
    return buf;
}

inline std::string fmt_scale(double s) {
    if (!(s > 0.0)) return "NONE (UNDEFORMED)";
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.3G", s);
    return buf;
}

struct Projection {
    bool is3d = false;
    double scale = 1.0;
    double cx = 0.0, cy = 0.0;
    int rect_x0 = 0, rect_y0 = 0, rect_w = 1, rect_h = 1;
    double yaw_c = 1, yaw_s = 0, pitch_c = 1, pitch_s = 0;
    double mid_u = 0.0, mid_v = 0.0;

    void init(const Mesh& m, const std::vector<Node>& pts, bool is_3d, int x0, int y0, int w, int h) {
        is3d = is_3d;
        rect_x0 = x0; rect_y0 = y0; rect_w = w; rect_h = h;
        // Fixed isometric-like 3D view direction.
        const double yaw = 0.6, pitch = 0.45;
        yaw_c = std::cos(yaw); yaw_s = std::sin(yaw);
        pitch_c = std::cos(pitch); pitch_s = std::sin(pitch);
        double umin = 1e300, umax = -1e300, vmin = 1e300, vmax = -1e300;
        for (const auto& p : pts) {
            double u = 0, v = 0;
            proj_world(p, u, v);
            umin = std::min(umin, u); umax = std::max(umax, u);
            vmin = std::min(vmin, v); vmax = std::max(vmax, v);
        }
        if (!(umax > umin)) { umin -= 1.0; umax += 1.0; }
        if (!(vmax > vmin)) { vmin -= 1.0; vmax += 1.0; }
        double su = w / (umax - umin);
        double sv = h / (vmax - vmin);
        scale = std::min(su, sv);
        mid_u = 0.5 * (umin + umax);
        mid_v = 0.5 * (vmin + vmax);
        (void)m;
    }

    void proj_world(const Node& p, double& u, double& v) const {
        if (!is3d) { u = p.x; v = p.y; return; }
        double rx = p.x * yaw_c - p.y * yaw_s;
        double tmp = p.x * yaw_s + p.y * yaw_c;
        u = rx;
        v = p.z * pitch_c - tmp * pitch_s;
    }
    void project(const Node& p, int& x, int& y, double* depth = nullptr) const {
        double u, v;
        proj_world(p, u, v);
        x = rect_x0 + rect_w / 2 + static_cast<int>(std::lround((u - mid_u) * scale));
        y = rect_y0 + rect_h / 2 - static_cast<int>(std::lround((v - mid_v) * scale));
        if (depth) {
            if (!is3d) *depth = 0.477;
            else {
                double tmp = p.x * yaw_s + p.y * yaw_c;
                *depth = p.z * pitch_s + tmp * pitch_c;
            }
        }
    }
    void dir_to_pixels(double dx, double dy, double dz, double& px, double& py) const {
        double u, v;
        if (!is3d) { u = dx; v = dy; }
        else {
            u = dx * yaw_c - dy * yaw_s;
            double tmp = dx * yaw_s + dy * yaw_c;
            v = dz * pitch_c - tmp * pitch_s;
        }
        px = u * scale;
        py = -v * scale;
    }
    double model_diag(const std::vector<Node>& pts) const {
        double xmin = 1e300, xmax = -1e300, ymin = 1e300, ymax = -1e300, zmin = 1e300, zmax = -1e300;
        for (const auto& p : pts) {
            xmin = std::min(xmin, p.x); xmax = std::max(xmax, p.x);
            ymin = std::min(ymin, p.y); ymax = std::max(ymax, p.y);
            zmin = std::min(zmin, p.z); zmax = std::max(zmax, p.z);
        }
        return std::sqrt((xmax - xmin) * (xmax - xmin) + (ymax - ymin) * (ymax - ymin) +
                         (zmax - zmin) * (zmax - zmin));
    }
};

inline Node deformed_node(const Mesh& m, int nid, const std::vector<double>* u, double scale) {
    Node p = m.nodes[static_cast<size_t>(nid)];
    if (u && static_cast<int>(u->size()) == m.num_dofs()) {
        int dim = m.effective_dim();
        p.x += scale * (*u)[static_cast<size_t>(m.dof_index(nid, 0))];
        p.y += scale * (*u)[static_cast<size_t>(m.dof_index(nid, 1))];
        if (dim == 3) p.z += scale * (*u)[static_cast<size_t>(m.dof_index(nid, 2))];
    }
    return p;
}

inline double auto_deform_scale(const Mesh& m, const std::vector<double>* u) {
    if (!u || static_cast<int>(u->size()) != m.num_dofs()) return 0.0;
    double maxu = 0.0;
    int dim = m.effective_dim();
    for (int i = 0; i < m.num_nodes(); ++i) {
        double s = 0.0;
        for (int d = 0; d < dim; ++d) {
            double v = (*u)[static_cast<size_t>(m.dof_index(i, d))];
            s += v * v;
        }
        maxu = std::max(maxu, std::sqrt(s));
    }
    if (maxu <= 1e-30) return 0.0;
    double xmin = 1e300, xmax = -1e300, ymin = 1e300, ymax = -1e300, zmin = 1e300, zmax = -1e300;
    for (const auto& p : m.nodes) {
        xmin = std::min(xmin, p.x); xmax = std::max(xmax, p.x);
        ymin = std::min(ymin, p.y); ymax = std::max(ymax, p.y);
        zmin = std::min(zmin, p.z); zmax = std::max(zmax, p.z);
    }
    double diag = std::sqrt((xmax - xmin) * (xmax - xmin) + (ymax - ymin) * (ymax - ymin) +
                            (zmax - zmin) * (zmax - zmin));
    if (diag <= 0.0) return 1.0;
    double raw = 0.08 * diag / maxu;
    double mag = std::pow(10.0, std::floor(std::log10(raw)));
    double mant = raw / mag;
    double nice = (mant < 1.5) ? 1.0 : (mant < 3.0 ? 2.0 : (mant < 7.0 ? 5.0 : 10.0));
    return nice * mag;
}

struct Face {
    std::vector<int> nodes;
    int stress_idx = -1;
    int elem_id = -1;
};

inline void build_render_faces(const Mesh& m, std::vector<Face>& faces,
                               std::vector<Node>& element_centroids) {
    const int nq = m.num_quads();
    const int nq8 = m.num_quad8s();
    const int nt = m.num_tris();
    const int nh = m.num_hexes();
    const int nt4 = m.num_tets();
    const int nt10 = m.num_tet10s();
    const int total = nq + nq8 + nt + nh + nt4 + nt10;
    element_centroids.assign(static_cast<size_t>(std::max(1, total)), Node{0, 0, 0});
    std::vector<char> has_centroid(static_cast<size_t>(std::max(1, total)), 0);
    auto set_centroid = [&](int idx, const std::vector<int>& ids) {
        if (idx < 0 || idx >= total) return;
        Node c{0, 0, 0};
        for (int id : ids) {
            c.x += m.nodes[static_cast<size_t>(id)].x;
            c.y += m.nodes[static_cast<size_t>(id)].y;
            c.z += m.nodes[static_cast<size_t>(id)].z;
        }
        double k = 1.0 / static_cast<double>(ids.size());
        element_centroids[static_cast<size_t>(idx)] = {c.x * k, c.y * k, c.z * k};
        has_centroid[static_cast<size_t>(idx)] = 1;
    };

    int off = 0;
    for (int e = 0; e < nq; ++e) {
        Face f; const auto& el = m.quad_elements[e];
        f.nodes = {el[0], el[1], el[2], el[3]};
        f.stress_idx = off + e; f.elem_id = off + e;
        faces.push_back(f);
        set_centroid(f.stress_idx, f.nodes);
    }
    off += nq;
    for (int e = 0; e < nq8; ++e) {
        Face f; const auto& el = m.quad8_elements[e];
        f.nodes = {el[0], el[1], el[2], el[3]};
        f.stress_idx = off + e; f.elem_id = off + e;
        faces.push_back(f);
        set_centroid(f.stress_idx, f.nodes);
    }
    off += nq8;
    for (int e = 0; e < nt; ++e) {
        Face f; const auto& el = m.tri_elements[e];
        f.nodes = {el[0], el[1], el[2]};
        f.stress_idx = off + e; f.elem_id = off + e;
        faces.push_back(f);
        set_centroid(f.stress_idx, f.nodes);
    }
    off += nt;
    const int hex_off = off;
    off += nh;
    const int tet_off = off;
    off += nt4;
    const int tet10_off = off;

    auto face_key = [](std::array<int, 4> key, int n) {
        std::array<int, 4> k = {key[0], key[1], key[2], (n == 4 ? key[3] : -1)};
        if (n == 3) std::sort(k.begin(), k.begin() + 3);
        else std::sort(k.begin(), k.end());
        return std::to_string(k[0]) + ":" + std::to_string(k[1]) + ":" +
               std::to_string(k[2]) + ":" + std::to_string(k[3]);
    };
    struct PendingFace { Face face; std::string key; };
    std::vector<PendingFace> pending;
    auto add_face = [&](const std::vector<int>& ids, int sidx, int eid) {
        if (ids.size() < 3) return;
        Face f; f.nodes = ids; f.stress_idx = sidx; f.elem_id = eid;
        std::array<int, 4> key = {ids[0], ids[1 % ids.size()], ids[2 % ids.size()],
                                  ids.size() >= 4 ? ids[3] : -1};
        pending.push_back({f, face_key(key, std::min<size_t>(4, ids.size()))});
    };

    const int F4[4][3] = {{0, 2, 1}, {0, 1, 3}, {1, 2, 3}, {2, 0, 3}};
    for (int e = 0; e < nh; ++e) {
        const auto& el = m.hex_elements[e];
        std::vector<int> all(el.begin(), el.end());
        set_centroid(hex_off + e, all);
        const int H[6][4] = {{0, 1, 2, 3}, {4, 5, 6, 7}, {0, 1, 5, 4},
                             {1, 2, 6, 5}, {2, 3, 7, 6}, {3, 0, 4, 7}};
        for (int fi = 0; fi < 6; ++fi) {
            std::vector<int> ids(4);
            for (int k = 0; k < 4; ++k) ids[static_cast<size_t>(k)] = el[static_cast<size_t>(H[fi][k])];
            add_face(ids, hex_off + e, hex_off + e);
        }
    }
    for (int e = 0; e < nt4; ++e) {
        const auto& el = m.tet_elements[e];
        std::vector<int> all(el.begin(), el.end());
        set_centroid(tet_off + e, all);
        for (int fi = 0; fi < 4; ++fi) {
            std::vector<int> ids = {el[static_cast<size_t>(F4[fi][0])],
                                    el[static_cast<size_t>(F4[fi][1])],
                                    el[static_cast<size_t>(F4[fi][2])]};
            add_face(ids, tet_off + e, tet_off + e);
        }
    }
    for (int e = 0; e < nt10; ++e) {
        const auto& el = m.tet10_elements[e];
        std::vector<int> all = {el[0], el[1], el[2], el[3]};
        set_centroid(tet10_off + e, all);
        for (int fi = 0; fi < 4; ++fi) {
            std::vector<int> ids = {el[static_cast<size_t>(F4[fi][0])],
                                    el[static_cast<size_t>(F4[fi][1])],
                                    el[static_cast<size_t>(F4[fi][2])]};
            add_face(ids, tet10_off + e, tet10_off + e);
        }
    }
    // Keep only boundary faces when the mesh is 3D.
    if (m.effective_dim() == 3) {
        std::map<std::string, int> counts;
        for (const auto& pf : pending) counts[pf.key]++;
        for (const auto& pf : pending)
            if (counts[pf.key] == 1) faces.push_back(pf.face);
    }
}

// Simple 3x3 symmetric eigen decomposition via Jacobi rotations.
inline void eigen3(double A[3][3], double values[3], double vecs[3][3]) {
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            vecs[i][j] = (i == j) ? 1.0 : 0.0;
    for (int sweep = 0; sweep < 32; ++sweep) {
        double off = std::abs(A[0][1]) + std::abs(A[0][2]) + std::abs(A[1][2]);
        if (off < 1e-18) break;
        for (int p = 0; p < 2; ++p) {
            for (int q = p + 1; q < 3; ++q) {
                if (std::abs(A[p][q]) < 1e-18) continue;
                double theta = 0.5 * std::atan2(2.0 * A[p][q], A[q][q] - A[p][p]);
                double c = std::cos(theta), s = std::sin(theta);
                for (int k = 0; k < 3; ++k) {
                    double akp = A[k][p], akq = A[k][q];
                    A[k][p] = c * akp - s * akq;
                    A[k][q] = s * akp + c * akq;
                }
                for (int k = 0; k < 3; ++k) {
                    double apk = A[p][k], aqk = A[q][k];
                    A[p][k] = c * apk - s * aqk;
                    A[q][k] = s * apk + c * aqk;
                }
                for (int k = 0; k < 3; ++k) {
                    double vkp = vecs[k][p], vkq = vecs[k][q];
                    vecs[k][p] = c * vkp - s * vkq;
                    vecs[k][q] = s * vkp + c * vkq;
                }
            }
        }
    }
    values[0] = A[0][0]; values[1] = A[1][1]; values[2] = A[2][2];
}

struct FinishOpts {
    std::string title;
    std::string units;
    std::string source_field;
    std::string run_name;
    std::string min_text = "NA";
    std::string max_text = "NA";
    std::string deform_text = "NONE";
    bool colorbar = false;
    double min_val = 0.0;
    double max_val = 1.0;
    std::string extra_line;
};

inline void finish_and_write(const std::string& path, png::Canvas& c, const FinishOpts& o) {
    const png::RGB ink = png::rgb(25, 30, 40);
    const png::RGB muted = png::rgb(90, 98, 110);
    c.text(16, 10, o.title, ink, 2);
    c.text(16, 34, "SOURCE FIELD: " + o.source_field + " | UNITS: " + o.units +
                        " | RUN: " + o.run_name, muted, 1);
    c.text(16, 48, "MIN: " + o.min_text + "  MAX: " + o.max_text +
                        "  DEFORMATION SCALE: " + o.deform_text, muted, 1);
    if (!o.extra_line.empty()) c.text(16, 62, o.extra_line, muted, 1);
    if (o.colorbar) {
        const int x0 = 210, x1 = 610, y0 = 506, h = 12;
        for (int x = x0; x < x1; ++x) {
            double t = static_cast<double>(x - x0) / static_cast<double>(x1 - x0);
            auto col = png::colormap(t, 0);
            for (int y = y0; y < y0 + h; ++y) c.set(x, y, col);
        }
        c.rect(x0, y0, x1, y0 + h, ink, 1);
        c.text(x0, y0 + h + 6, "MIN " + o.min_text, muted, 1);
        std::string mx = "MAX " + o.max_text;
        c.text(x1 - c.text_width(mx, 1), y0 + h + 6, mx, muted, 1);
    }
    png::write_png(path, c);
}

// Draw filled polygons with scalar colour or wireframe; returns nothing.
inline void draw_faces(png::Canvas& c, const std::vector<Face>& faces,
                       const std::vector<int>& deformed_ids_dummy,
                       const std::vector<Node>& node_pos, const Projection& proj,
                       const std::vector<double>* scalar, double vmin, double vmax,
                       bool wire_only, png::RGB wire_color = png::rgb(45, 52, 66)) {
    (void)deformed_ids_dummy;
    std::vector<int> px(node_pos.size()), py(node_pos.size());
    std::vector<double> depth(node_pos.size());
    for (size_t i = 0; i < node_pos.size(); ++i) proj.project(node_pos[i], px[i], py[i], &depth[i]);
    std::vector<const Face*> order;
    order.reserve(faces.size());
    for (const auto& f : faces) order.push_back(&f);
    if (proj.is3d) {
        std::sort(order.begin(), order.end(), [&](const Face* a, const Face* b) {
            double da = 0.0, db = 0.0;
            for (int id : a->nodes) da += depth[static_cast<size_t>(id)];
            for (int id : b->nodes) db += depth[static_cast<size_t>(id)];
            return da < db;
        });
    }
    for (const Face* f : order) {
        png::RGB fill = png::rgb(226, 232, 240);
        if (!wire_only && scalar && f->stress_idx >= 0 &&
            f->stress_idx < static_cast<int>(scalar->size())) {
            double v = (*scalar)[static_cast<size_t>(f->stress_idx)];
            double t = (vmax > vmin) ? (v - vmin) / (vmax - vmin) : 0.5;
            fill = png::colormap(t, 0);
        }
        const auto& ids = f->nodes;
        for (size_t k = 1; k + 1 < ids.size(); ++k) {
            c.triangle(px[static_cast<size_t>(ids[0])], py[static_cast<size_t>(ids[0])],
                       px[static_cast<size_t>(ids[k])], py[static_cast<size_t>(ids[k])],
                       px[static_cast<size_t>(ids[k + 1])], py[static_cast<size_t>(ids[k + 1])], fill);
        }
        for (size_t k = 0; k < ids.size(); ++k) {
            int a = ids[k], b = ids[(k + 1) % ids.size()];
            c.line(px[static_cast<size_t>(a)], py[static_cast<size_t>(a)],
                   px[static_cast<size_t>(b)], py[static_cast<size_t>(b)], wire_color, 1);
        }
    }
}

// Boundary triangles (constraints) and load arrows from job BCs.
inline void draw_bc_symbols(png::Canvas& c, const job::Job& j, const Mesh& m,
                            const std::vector<Node>& node_pos, const Projection& proj) {
    const int dim = m.effective_dim();
    std::set<int> constrained_nodes;
    std::map<int, std::array<double, 3>> forces;
    for (const auto& bc : j.bcs) {
        if (bc.type == "constraint" || bc.type == "temperature") {
            const std::vector<int> ids = job::node_ids_for(j, m, bc);
            constrained_nodes.insert(ids.begin(), ids.end());
        } else if (bc.type == "force") {
            const std::vector<int> ids = job::node_ids_for(j, m, bc);
            for (int id : ids) {
                auto& f = forces[id];
                f[0] += bc.components.size() > 0 ? bc.components[0] : 0.0;
                f[1] += bc.components.size() > 1 ? bc.components[1] : 0.0;
                f[2] += bc.components.size() > 2 ? bc.components[2] : 0.0;
            }
        } else if (bc.type == "heat_flux") {
            const std::vector<int> ids = job::node_ids_for(j, m, bc);
            for (int id : ids) forces[id][1] -= 1.0;
        }
    }
    std::vector<int> conv, force_nodes;
    for (int id : constrained_nodes) {
        int x, y;
        proj.project(node_pos[static_cast<size_t>(id)], x, y);
        png::RGB col = png::rgb(232, 176, 32);
        c.triangle(x, y - 9, x - 7, y + 4, x + 7, y + 4, col);
        c.line(x, y - 9, x - 7, y + 4, png::rgb(120, 86, 10), 1);
        c.line(x - 7, y + 4, x + 7, y + 4, png::rgb(120, 86, 10), 1);
        c.line(x + 7, y + 4, x, y - 9, png::rgb(120, 86, 10), 1);
    }
    double max_f = 0.0;
    for (const auto& kv : forces) {
        const auto& f = kv.second;
        max_f = std::max(max_f, std::sqrt(f[0] * f[0] + f[1] * f[1] + f[2] * f[2]));
    }
    if (max_f <= 0.0) return;
    for (const auto& kv : forces) {
        int x, y;
        proj.project(node_pos[static_cast<size_t>(kv.first)], x, y);
        const auto& f = kv.second;
        double px, py;
        proj.dir_to_pixels(f[0], f[1], f[2], px, py);
        double len = std::sqrt(px * px + py * py);
        if (len < 1e-12) continue;
        double fscale = 26.0 / len;
        int x2 = x + static_cast<int>(std::lround(px * fscale));
        int y2 = y + static_cast<int>(std::lround(py * fscale));
        png::RGB col = png::rgb(20, 140, 60);
        c.line(x, y, x2, y2, col, 2);
        double ux = static_cast<double>(x2 - x), uy = static_cast<double>(y2 - y);
        double ul = std::max(1.0, std::sqrt(ux * ux + uy * uy));
        ux /= ul; uy /= ul;
        int hx = static_cast<int>(std::lround(-ux * 7 - uy * 4));
        int hy = static_cast<int>(std::lround(-uy * 7 + ux * 4));
        c.line(x2, y2, x2 + hx, y2 + hy, col, 2);
        c.line(x2, y2, x2 - hx, y2 - hy, col, 2);
    }
    (void)dim;
}

struct RenderContext {
    const Mesh* mesh = nullptr;
    std::vector<Face> faces;
    std::vector<Node> element_centroids;
    Node dummy{};
};

inline RenderContext make_context(const Mesh& m) {
    RenderContext ctx;
    ctx.mesh = &m;
    build_render_faces(m, ctx.faces, ctx.element_centroids);
    return ctx;
}

inline std::vector<Node> node_positions(const Mesh& m, const std::vector<double>* u, double scale) {
    std::vector<Node> pts(static_cast<size_t>(m.num_nodes()));
    for (int i = 0; i < m.num_nodes(); ++i)
        pts[static_cast<size_t>(i)] = deformed_node(m, i, u, scale);
    return pts;
}

struct ScalarPlotSpec {
    std::string file;
    std::string id;
    std::string title;
    std::string source_field;
    std::string units;
    const std::vector<double>* element_values = nullptr;
    double vmin = 0.0, vmax = 0.0;
    double scale = 0.0;
    const std::vector<double>* u = nullptr;
    std::string deformation_label;
    bool show_undeformed = false;
    std::string extra_line;
};

inline void add_generated(Manifest& man, const std::string& id, const std::string& title,
                          const std::string& file, const std::string& units,
                          double vmin, double vmax, double def_scale,
                          const std::string& source_field, const std::string& run_name,
                          const std::string& caption) {
    json::Value g = json::Value::object();
    g.set("id", json::Value::string(id));
    g.set("title", json::Value::string(title));
    g.set("file", json::Value::string(file));
    g.set("units", json::Value::string(units));
    g.set("min", json::Value::number(vmin));
    g.set("max", json::Value::number(vmax));
    g.set("deformation_scale", json::Value::number(def_scale));
    g.set("source_field", json::Value::string(source_field));
    g.set("run_name", json::Value::string(run_name));
    g.set("caption", json::Value::string(caption));
    man.generated.push(std::move(g));
    man.files.push_back(file);
}

inline std::string plot_path(const std::string& run_dir, const std::string& rel) {
    return (fs::path(run_dir) / rel).string();
}

inline Manifest generate_static(const std::string& run_dir, const std::string& run_name,
                                const job::Job& job, const Mesh& m,
                                const std::vector<double>& u,
                                const std::vector<postprocess::ElementStress>& stresses) {
    fs::create_directories(fs::path(run_dir) / "plots");
    Manifest man;
    RenderContext ctx = make_context(m);
    const bool is3d = (m.effective_dim() == 3);
    const double dscale = auto_deform_scale(m, &u);
    const std::string dlabel = fmt_scale(dscale);
    const std::vector<Node> pts_deformed = node_positions(m, &u, dscale);
    const std::vector<Node> pts_undeformed = node_positions(m, nullptr, 0.0);
    Projection proj_undef;
    proj_undef.init(m, pts_undeformed, is3d, 45, 62, 710, 408);

    auto write_contour = [&](const std::string& id, const std::string& file,
                             const std::string& title, const std::string& source_field,
                             const std::string& units, const std::vector<double>& vals,
                             const std::string& extra_line, bool show_undeformed) {
        (void)show_undeformed;
        double vmin = 0.0, vmax = 0.0;
        if (!vals.empty()) {
            vmin = *std::min_element(vals.begin(), vals.end());
            vmax = *std::max_element(vals.begin(), vals.end());
        }
        png::Canvas c(800, 570);
        Projection proj;
        proj.init(m, pts_deformed, is3d, 45, 62, 710, 408);
        c.rect(45, 62, 755, 470, png::rgb(150, 158, 170), 1);
        draw_faces(c, ctx.faces, {}, pts_deformed, proj, &vals, vmin, vmax, false);
        draw_bc_symbols(c, job, m, pts_deformed, proj);
        FinishOpts fo;
        fo.title = title;
        fo.units = units;
        fo.source_field = source_field;
        fo.run_name = run_name;
        fo.min_text = fmt(vmin);
        fo.max_text = fmt(vmax);
        fo.deform_text = dlabel;
        fo.colorbar = true;
        fo.min_val = vmin;
        fo.max_val = vmax;
        fo.extra_line = extra_line;
        finish_and_write(plot_path(run_dir, file), c, fo);
        std::string caption = title + ": " + source_field + " from " + fmt(vmin) + " to " +
                              fmt(vmax) + " " + units + "; deformation scale " + dlabel +
                              (is3d ? "; 3D isometric projection" : "; 2D view");
        add_generated(man, id, title, file, units, vmin, vmax, dscale, source_field,
                      run_name, caption);
    };

    // Mesh view (undeformed wireframe with light fill).
    {
        png::Canvas c(800, 570);
        c.rect(45, 62, 755, 470, png::rgb(150, 158, 170), 1);
        draw_faces(c, ctx.faces, {}, pts_undeformed, proj_undef, nullptr, 0, 1, true,
                   png::rgb(55, 65, 85));
        FinishOpts fo;
        fo.title = "MESH VIEW";
        fo.units = "N/A";
        fo.source_field = "mesh geometry";
        fo.run_name = run_name;
        fo.deform_text = "NONE (UNDEFORMED)";
        fo.extra_line = is3d ? "3D ISOMETRIC PROJECTION OF BOUNDARY FACES"
                              : "2D ELEMENT OUTLINE";
        finish_and_write(plot_path(run_dir, "plots/mesh_view.png"), c, fo);
        add_generated(man, "mesh_view", "MESH VIEW", "plots/mesh_view.png", "N/A",
                      m.num_nodes(), static_cast<double>(job::element_count(m)),
                      0.0, "mesh geometry", run_name,
                      "Undeformed mesh outline with " + std::to_string(m.num_nodes()) + " nodes");
    }

    // Deformed shape (wireframe).
    {
        png::Canvas c(800, 570);
        Projection p; p.init(m, pts_deformed, is3d, 45, 62, 710, 408);
        c.rect(45, 62, 755, 470, png::rgb(150, 158, 170), 1);
        draw_faces(c, ctx.faces, {}, pts_undeformed, p, nullptr, 0, 147, true,
                   png::rgb(200, 205, 214));
        draw_faces(c, ctx.faces, {}, pts_deformed, p, nullptr, 0, 147, true,
                   png::rgb(28, 86, 170));
        draw_bc_symbols(c, job, m, pts_deformed, p);
        FinishOpts fo;
        fo.title = "DEFORMED SHAPE";
        fo.units = "M";
        fo.source_field = "displacement";
        fo.run_name = run_name;
        fo.deform_text = dlabel;
        fo.extra_line = "BLUE: DEFORMED OUTLINE | LIGHT: UNDEFORMED OUTLINE";
        finish_and_write(plot_path(run_dir, "plots/deformed_shape.png"), c, fo);
        add_generated(man, "deformed_shape", "DEFORMED SHAPE", "plots/deformed_shape.png",
                      "M", 0.0, 0.0, dscale, "displacement", run_name,
                      "Deformed wireframe with undeformed outline; deformation scale " + dlabel);
    }

    auto stress_values = [&](const std::string& field) {
        std::vector<double> vals(stresses.size(), 0.0);
        for (size_t i = 0; i < stresses.size(); ++i) {
            const auto& s = stresses[i];
            if (field == "von_mises") vals[i] = s.von_mises;
            else if (field == "sigma_xx") vals[i] = s.sigma_xx;
            else if (field == "sigma_yy") vals[i] = s.sigma_yy;
            else if (field == "sigma_zz") vals[i] = s.sigma_zz;
            else if (field == "sigma_xy") vals[i] = s.sigma_xy;
            else if (field == "sigma_yz") vals[i] = s.sigma_yz;
            else if (field == "sigma_xz") vals[i] = s.sigma_xz;
        }
        return vals;
    };

    write_contour("stress_von_mises", "plots/stress_von_mises.png", "VON MISES STRESS",
                  "stress.von_mises", "PA", stress_values("von_mises"), "", false);
    write_contour("stress_sigma_xx", "plots/stress_sigma_xx.png", "SIGMA XX STRESS",
                  "stress.sigma_xx", "PA", stress_values("sigma_xx"), "", false);
    write_contour("stress_sigma_yy", "plots/stress_sigma_yy.png", "SIGMA YY STRESS",
                  "stress.sigma_yy", "PA", stress_values("sigma_yy"), "", false);
    if (is3d) {
        write_contour("stress_sigma_zz", "plots/stress_sigma_zz.png", "SIGMA ZZ STRESS",
                      "stress.sigma_zz", "PA", stress_values("sigma_zz"), "", false);
        write_contour("stress_sigma_yz", "plots/stress_sigma_yz.png", "SIGMA YZ STRESS",
                      "stress.sigma_yz", "PA", stress_values("sigma_yz"), "", false);
        write_contour("stress_sigma_xz", "plots/stress_sigma_xz.png", "SIGMA XZ STRESS",
                      "stress.sigma_xz", "PA", stress_values("sigma_xz"), "", false);
    } else {
        // sigma_yz/sigma_xz are not applicable in 2D; record as recommended-not-applicable
        for (const char* f : {"stress_sigma_yz", "stress_sigma_xz"}) {
            json::Value r = json::Value::object();
            r.set("id", json::Value::string(f));
            r.set("title", json::Value::string(std::string(f) + " CONTOUR"));
            r.set("reason", json::Value::string("not applicable to a 2D model; out-of-plane shear stress is zero in the plane stress/strain formulation"));
            r.set("data_file", json::Value::string(""));
            man.recommended.push(std::move(r));
        }
    }
    write_contour("stress_sigma_xy", "plots/stress_sigma_xy.png", "SIGMA XY STRESS",
                  "stress.sigma_xy", "PA", stress_values("sigma_xy"), "", false);

    // Principal stress vectors plot.
    {
        png::Canvas c(800, 570);
        Projection p; p.init(m, pts_undeformed, is3d, 45, 62, 710, 408);
        c.rect(45, 62, 755, 470, png::rgb(150, 158, 170), 1);
        draw_faces(c, ctx.faces, {}, pts_undeformed, p, nullptr, 0, 1, true,
                   png::rgb(170, 178, 190));
        double maxabs = 0.0, smin = 0.0, smax = 0.0;
        for (const auto& s : stresses) {
            double m1 = std::abs(s.sigma_1), m2 = std::abs(s.sigma_2), m3 = std::abs(s.sigma_3);
            maxabs = std::max({maxabs, m1, m2, m3});
            smin = std::min({smin, s.sigma_1, s.sigma_2, s.sigma_3});
            smax = std::max({smax, s.sigma_1, s.sigma_2, s.sigma_3});
        }
        if (maxabs <= 0.0) maxabs = 1.0;
        double diag_world = p.model_diag(pts_undeformed);
        auto draw_arrow_2d = [&](int cx, int cy, double vx, double vy, double len, png::RGB col) {
            double l = std::sqrt(vx * vx + vy * vy);
            if (l < 1e-15) return;
            int x2 = cx + static_cast<int>(std::lround(vx / l * len));
            int y2 = cy + static_cast<int>(std::lround(vy / l * len));
            c.line(cx, cy, x2, y2, col, 2);
            int x1 = cx - static_cast<int>(std::lround(vx / l * len * 0.35));
            int y1 = cy - static_cast<int>(std::lround(vy / l * len * 0.35));
            c.line(x1, y1, x2, y2, col, 2);
        };
        double maxval = 0.0;
        (void)maxval;
        for (size_t i = 0; i < stresses.size(); ++i) {
            if (i >= ctx.element_centroids.size()) continue;
            const auto& cen = ctx.element_centroids[i];
            if (!std::isfinite(cen.x)) continue;
            Node pos = cen;
            int cx, cy;
            p.project(pos, cx, cy);
            const auto& s = stresses[i];
            // 2D principal directions from in-plane tensor; 3D via Jacobi on full tensor.
            double vals[3];
            double vecs[3][3];
            if (!is3d) {
                double theta = 0.5 * std::atan2(2.0 * s.sigma_xy, s.sigma_xx - s.sigma_yy);
                vals[0] = s.sigma_1; vals[1] = s.sigma_2; vals[2] = 0.0;
                vecs[0][0] = std::cos(theta); vecs[1][0] = std::sin(theta); vecs[2][0] = 0.0;
                vecs[0][1] = -std::sin(theta); vecs[1][1] = std::cos(theta); vecs[2][1] = 0.0;
                vecs[0][2] = 0; vecs[1][2] = 0; vecs[2][2] = 1;
            } else {
                double A[3][3] = {{s.sigma_xx, s.sigma_xy, s.sigma_xz},
                                  {s.sigma_xy, s.sigma_yy, s.sigma_yz},
                                  {s.sigma_xz, s.sigma_yz, s.sigma_zz}};
                eigen3(A, vals, vecs);
            }
            // Order by absolute magnitude for clear display.
            int idx[3] = {0, 1, 2};
            std::sort(idx, idx + 3, [&](int a, int b) { return std::abs(vals[a]) > std::abs(vals[b]); });
            for (int k = 0; k < (is3d ? 2 : 2); ++k) {
                int vi = idx[k];
                double v = vals[vi];
                double px, py;
                p.dir_to_pixels(vecs[0][vi], vecs[1][vi], vecs[2][vi], px, py);
                double len = std::max(3.0, 0.07 * diag_world * p.scale * (std::abs(v) / maxabs));
                png::RGB col = (v >= 0.0)
                                   ? (k == 0 ? png::rgb(215, 40, 40) : png::rgb(245, 130, 120))
                                   : (k == 0 ? png::rgb(40, 80, 215) : png::rgb(120, 160, 245));
                draw_arrow_2d(cx, cy, px, py, len, col);
            }
        }
        draw_bc_symbols(c, job, m, pts_undeformed, p);
        FinishOpts fo;
        fo.title = "PRINCIPAL STRESS VECTORS";
        fo.units = "PA";
        fo.source_field = "stress.sigma_1 / stress.sigma_2";
        fo.run_name = run_name;
        fo.min_text = fmt(smin);
        fo.max_text = fmt(smax);
        fo.deform_text = "NONE (UNDEFORMED)";
        fo.extra_line = "RED: TENSION | BLUE: COMPRESSION | LENGTH PROPORTIONAL TO PRINCIPAL MAGNITUDE";
        finish_and_write(plot_path(run_dir, "plots/principal_stress_vectors.png"), c, fo);
        add_generated(man, "principal_stress_vectors", "PRINCIPAL STRESS VECTORS",
                      "plots/principal_stress_vectors.png", "PA", smin, smax, 0.0,
                      "stress.sigma_1 / stress.sigma_2", run_name,
                      "Principal stress direction and sign at element centroids; red tension, blue compression");
    }

    // Boundary and load symbols plot.
    {
        png::Canvas c(800, 570);
        c.rect(45, 62, 755, 470, png::rgb(150, 158, 170), 1);
        draw_faces(c, ctx.faces, {}, pts_undeformed, proj_undef, nullptr, 0, 1, true,
                   png::rgb(90, 100, 120));
        draw_bc_symbols(c, job, m, pts_undeformed, proj_undef);
        FinishOpts fo;
        fo.title = "BOUNDARY CONDITIONS AND LOADS";
        fo.units = "N/A";
        fo.source_field = "constraints and loads from job";
        fo.run_name = run_name;
        fo.deform_text = "NONE (UNDEFORMED)";
        fo.extra_line = "YELLOW TRIANGLES: CONSTRAINTS | GREEN ARROWS: NODAL FORCE VECTORS";
        finish_and_write(plot_path(run_dir, "plots/boundary_loads.png"), c, fo);
        add_generated(man, "boundary_loads", "BOUNDARY CONDITIONS AND LOADS",
                      "plots/boundary_loads.png", "N/A", 0.0, 0.0, 0.0,
                      "constraints and loads from job", run_name,
                      "Constraint and load symbols at their resolved model locations");
    }

    // Recommended convergence and verification-history plots not generated here.
    {
        json::Value r = json::Value::object();
        r.set("id", json::Value::string("convergence_plot"));
        r.set("title", json::Value::string("MESH CONVERGENCE"));
        r.set("reason", json::Value::string("no mesh family or convergence study data in this single-mesh run"));
        r.set("data_file", json::Value::string(""));
        man.recommended.push(std::move(r));
        json::Value v = json::Value::object();
        v.set("id", json::Value::string("verification_history"));
        v.set("title", json::Value::string("RESIDUAL OR ENERGY HISTORY"));
        v.set("reason", json::Value::string("per-iteration residual history is not recorded in this single linear solve; verification.json stores final metrics"));
        v.set("data_file", json::Value::string("verification.json"));
        man.recommended.push(std::move(v));
    }
    return man;
}

inline Manifest generate_modal(const std::string& run_dir, const std::string& run_name,
                               const job::Job& job, const Mesh& m,
                               const std::vector<double>& freqs_hz,
                               const std::vector<std::vector<double>>& modes) {
    fs::create_directories(fs::path(run_dir) / "plots");
    Manifest man;
    RenderContext ctx = make_context(m);
    const bool is3d = (m.effective_dim() == 3);
    const std::vector<Node> pts_undeformed = node_positions(m, nullptr, 0.0);
    Projection proj;
    proj.init(m, pts_undeformed, is3d, 45, 62, 710, 408);

    // mesh view
    {
        png::Canvas c(800, 570);
        c.rect(45, 62, 755, 470, png::rgb(150, 158, 170), 1);
        draw_faces(c, ctx.faces, {}, pts_undeformed, proj, nullptr, 0, 1, true,
                   png::rgb(55, 65, 85));
        FinishOpts fo;
        fo.title = "MESH VIEW"; fo.units = "N/A"; fo.source_field = "mesh geometry";
        fo.run_name = run_name; fo.deform_text = "NONE (UNDEFORMED)";
        finish_and_write(plot_path(run_dir, "plots/mesh_view.png"), c, fo);
        add_generated(man, "mesh_view", "MESH VIEW", "plots/mesh_view.png", "N/A",
                      static_cast<double>(m.num_nodes()), static_cast<double>(job::element_count(m)),
                      0.0, "mesh geometry", run_name, "Undeformed mesh outline");
    }
    // boundary loads
    {
        png::Canvas c(800, 570);
        c.rect(45, 62, 755, 470, png::rgb(150, 158, 170), 1);
        draw_faces(c, ctx.faces, {}, pts_undeformed, proj, nullptr, 266, 267, true,
                   png::rgb(90, 100, 120));
        draw_bc_symbols(c, job, m, pts_undeformed, proj);
        FinishOpts fo;
        fo.title = "BOUNDARY CONDITIONS"; fo.units = "N/A";
        fo.source_field = "constraints from job"; fo.run_name = run_name;
        fo.deform_text = "NONE (UNDEFORMED)";
        fo.extra_line = "YELLOW TRIANGLES: CONSTRAINTS";
        finish_and_write(plot_path(run_dir, "plots/boundary_loads.png"), c, fo);
        add_generated(man, "boundary_loads", "BOUNDARY CONDITIONS", "plots/boundary_loads.png",
                      "N/A", 0.0, 0.0, 0.0, "constraints from job", run_name,
                      "Constraint symbols at their resolved model locations");
    }
    const size_t max_modes = std::min<size_t>(modes.size(), 5);
    for (size_t j = 0; j < max_modes; ++j) {
        const auto& mode = modes[j];
        double scale = auto_deform_scale(m, &mode);
        std::string dlabel = fmt_scale(scale);
        std::vector<Node> pts = node_positions(m, &mode, scale);
        Projection p; p.init(m, pts, is3d, 45, 62, 710, 408);
        // per-element magnitude average for colour
        std::vector<double> vals(ctx.faces.size(), 0.0);
        double vmin = 1e300, vmax = -1e300;
        for (size_t fi = 0; fi < ctx.faces.size(); ++fi) {
            double v = 0.0;
            for (int id : ctx.faces[fi].nodes) {
                double mag = 0.0;
                for (int d = 0; d < m.effective_dim(); ++d) {
                    double dv = mode[static_cast<size_t>(m.dof_index(id, d))];
                    mag += dv * dv;
                }
                v += std::sqrt(mag);
            }
            v /= static_cast<double>(ctx.faces[fi].nodes.size());
            // map stress_idx to element value: reuse stress_idx field index space by
            // storing per-face colour directly through a scalar array indexed by stress_idx
            vals[fi] = v;
        }
        // draw custom face colours by building scalar array aligned to stress indices
        int max_idx = 0;
        for (const auto& f : ctx.faces) max_idx = std::max(max_idx, f.stress_idx + 1);
        std::vector<double> elem_scalar(static_cast<size_t>(std::max(1, max_idx)), 0.0);
        std::vector<int> seen(static_cast<size_t>(std::max(1, max_idx)), 0);
        for (size_t fi = 0; fi < ctx.faces.size(); ++fi) {
            int si = ctx.faces[fi].stress_idx;
            if (si >= 0) {
                elem_scalar[static_cast<size_t>(si)] += vals[fi];
                seen[static_cast<size_t>(si)]++;
            }
        }
        for (size_t i = 0; i < elem_scalar.size(); ++i)
            if (seen[i]) elem_scalar[i] /= static_cast<double>(seen[i]);
        for (double v : elem_scalar) { vmin = std::min(vmin, v); vmax = std::max(vmax, v); }
        if (vmin > vmax) { vmin = 0; vmax = 1; }
        png::Canvas c(800, 570);
        c.rect(45, 62, 755, 470, png::rgb(150, 158, 170), 1);
        draw_faces(c, ctx.faces, {}, pts, p, &elem_scalar, vmin, vmax, false);
        draw_bc_symbols(c, job, m, pts, p);
        FinishOpts fo;
        fo.title = "MODE " + std::to_string(j + 1) + " SHAPE";
        fo.units = "NORMALIZED";
        fo.source_field = "mode_shape (f=" + fmt(freqs_hz[j]) + " Hz)";
        fo.run_name = run_name;
        fo.min_text = fmt(vmin);
        fo.max_text = fmt(vmax);
        fo.deform_text = dlabel;
        fo.colorbar = true;
        fo.min_val = vmin; fo.max_val = vmax;
        std::string rel = "plots/mode_" + std::to_string(j + 1) + ".png";
        finish_and_write(plot_path(run_dir, rel), c, fo);
        add_generated(man, "mode_" + std::to_string(j + 1),
                      "MODE " + std::to_string(j + 1) + " SHAPE", rel, "NORMALIZED",
                      vmin, vmax, scale, "mode_shape", run_name,
                      "Mode " + std::to_string(j + 1) + " shape at " + fmt(freqs_hz[j]) +
                          " Hz; colours show normalized displacement magnitude; deformation scale " + dlabel);
    }
    for (size_t j = max_modes; j < modes.size(); ++j) {
        json::Value r = json::Value::object();
        r.set("id", json::Value::string("mode_" + std::to_string(j + 1)));
        r.set("title", json::Value::string("MODE " + std::to_string(j + 1) + " SHAPE"));
        r.set("reason", json::Value::string("generated mode plot cap is 5 per run; full frequency list is in modal.json"));
        r.set("data_file", json::Value::string("modal.json"));
        man.recommended.push(std::move(r));
    }
    {
        json::Value r = json::Value::object();
        r.set("id", json::Value::string("convergence_plot"));
        r.set("title", json::Value::string("MESH CONVERGENCE"));
        r.set("reason", json::Value::string("no mesh family or convergence study data in this single-mesh run"));
        r.set("data_file", json::Value::string(""));
        man.recommended.push(std::move(r));
        json::Value v = json::Value::object();
        v.set("id", json::Value::string("verification_history"));
        v.set("title", json::Value::string("RESIDUAL OR ENERGY HISTORY"));
        v.set("reason", json::Value::string("iteration history is not recorded in this run; verification.json stores final metrics"));
        v.set("data_file", json::Value::string("verification.json"));
        man.recommended.push(std::move(v));
    }
    return man;
}

inline std::vector<std::array<double, 3>> compute_flux_vectors_3d(
    const Mesh& m, const std::vector<double>& T,
    std::vector<double>& mags) {
    std::vector<std::array<double, 3>> flux(static_cast<size_t>(m.num_tet10s()), {0, 0, 0});
    mags.assign(static_cast<size_t>(m.num_tet10s()), 0.0);
    for (int e = 0; e < m.num_tet10s(); ++e) {
        const auto& elem = m.tet10_elements[e];
        std::array<Node, 10> nodes;
        for (int i = 0; i < 10; ++i) nodes[static_cast<size_t>(i)] = m.nodes[static_cast<size_t>(elem[static_cast<size_t>(i)])];
        try {
            auto J = elements::T10Element::jacobian(nodes, 0.25, 0.25, 0.25);
            auto invJ = elements::T10Element::inv3(J);
            auto dN = elements::T10Element::shape_derivs(0.25, 0.25, 0.25);
            double gx = 0, gy = 0, gz = 0;
            for (int i = 0; i < 10; ++i) {
                double dNdx = invJ[0] * dN[i][0] + invJ[1] * dN[i][1] + invJ[2] * dN[i][2];
                double dNdy = invJ[3] * dN[i][0] + invJ[4] * dN[i][1] + invJ[5] * dN[i][2];
                double dNdz = invJ[6] * dN[i][0] + invJ[7] * dN[i][1] + invJ[8] * dN[i][2];
                double Ti = T[static_cast<size_t>(elem[static_cast<size_t>(i)])];
                gx += dNdx * Ti; gy += dNdy * Ti; gz += dNdz * Ti;
            }
            double k = m.material_for_element(e).k;
            flux[static_cast<size_t>(e)] = {-k * gx, -k * gy, -k * gz};
            mags[static_cast<size_t>(e)] = std::sqrt(gx * gx + gy * gy + gz * gz) * std::abs(k);
        } catch (...) {
            flux[static_cast<size_t>(e)] = {0, 0, 0};
            mags[static_cast<size_t>(e)] = 0.0;
        }
    }
    return flux;
}

inline Manifest generate_thermal(const std::string& run_dir, const std::string& run_name,
                                 const job::Job& job, const Mesh& m,
                                 const std::vector<double>& temperature,
                                 const std::vector<double>& flux_x,
                                 const std::vector<double>& flux_y,
                                 const std::vector<double>& flux_mag_2d) {
    fs::create_directories(fs::path(run_dir) / "plots");
    Manifest man;
    RenderContext ctx = make_context(m);
    const bool is3d = (m.effective_dim() == 3);
    std::vector<Node> pts = node_positions(m, nullptr, 0.0);
    Projection proj;
    proj.init(m, pts, is3d, 45, 62, 710, 408);

    // mesh view
    {
        png::Canvas c(800, 570);
        c.rect(45, 62, 755, 470, png::rgb(150, 158, 170), 1);
        draw_faces(c, ctx.faces, {}, pts, proj, nullptr, 0, 1, true, png::rgb(55, 65, 85));
        FinishOpts fo;
        fo.title = "MESH VIEW"; fo.units = "N/A"; fo.source_field = "mesh geometry";
        fo.run_name = run_name; fo.deform_text = "NONE (UNDEFORMED)";
        finish_and_write(plot_path(run_dir, "plots/mesh_view.png"), c, fo);
        add_generated(man, "mesh_view", "MESH VIEW", "plots/mesh_view.png", "N/A",
                      static_cast<double>(m.num_nodes()), static_cast<double>(job::element_count(m)),
                      0.0, "mesh geometry", run_name, "Undeformed mesh outline");
    }
        // temperature contour
    {
        int max_idx = 0;
        for (const auto& f : ctx.faces) max_idx = std::max(max_idx, f.stress_idx + 1);
        std::vector<double> sums(static_cast<size_t>(std::max(1, max_idx)), 0.0);
        std::vector<int> counts(static_cast<size_t>(std::max(1, max_idx)), 0);
        for (size_t fi = 0; fi < ctx.faces.size(); ++fi) {
            double v = 0.0;
            for (int id : ctx.faces[fi].nodes) v += temperature[static_cast<size_t>(id)];
            v /= static_cast<double>(ctx.faces[fi].nodes.size());
            int si = ctx.faces[fi].stress_idx;
            if (si >= 0) { sums[static_cast<size_t>(si)] += v; counts[static_cast<size_t>(si)]++; }
        }
        for (size_t i = 0; i < sums.size(); ++i) if (counts[i]) sums[i] /= counts[i];
        double vmin = 1e300, vmax = -1e300;
        for (double v : sums) { vmin = std::min(vmin, v); vmax = std::max(vmax, v); }
        png::Canvas c(800, 570);
        c.rect(45, 62, 755, 470, png::rgb(150, 158, 170), 1);
        draw_faces(c, ctx.faces, {}, pts, proj, &sums, vmin, vmax, false);
        draw_bc_symbols(c, job, m, pts, proj);
        FinishOpts fo;
        fo.title = "TEMPERATURE CONTOUR"; fo.units = "K";
        fo.source_field = "temperature"; fo.run_name = run_name;
        fo.min_text = fmt(vmin); fo.max_text = fmt(vmax);
        fo.deform_text = "NONE (UNDEFORMED)";
        fo.colorbar = true; fo.min_val = vmin; fo.max_val = vmax;
        finish_and_write(plot_path(run_dir, "plots/temperature_contour.png"), c, fo);
        add_generated(man, "temperature_contour", "TEMPERATURE CONTOUR",
                      "plots/temperature_contour.png", "K", vmin, vmax, 0.0,
                      "temperature", run_name,
                      "Steady temperature field from " + fmt(vmin) + " to " + fmt(vmax) + " K");
    }
    // heat flux vectors
    {
        std::vector<std::array<double, 3>> flux3;
        std::vector<double> mags;
        if (is3d) {
            flux3 = compute_flux_vectors_3d(m, temperature, mags);
        } else {
            const int nq = m.num_quads();
            flux3.assign(static_cast<size_t>(nq), {0, 0, 0});
            mags.assign(static_cast<size_t>(nq), 0.0);
            for (int e = 0; e < nq; ++e) {
                // flux arrays follow element ordering: Q4 then Q8 then T3 then H8...
                int idx = e;
                double fx = (idx < static_cast<int>(flux_x.size())) ? flux_x[static_cast<size_t>(idx)] : 0.0;
                double fy = (idx < static_cast<int>(flux_y.size())) ? flux_y[static_cast<size_t>(idx)] : 0.0;
                flux3[static_cast<size_t>(e)] = {fx, fy, 0.0};
                double mag = (idx < static_cast<int>(flux_mag_2d.size())) ? flux_mag_2d[static_cast<size_t>(idx)]
                                                                           : std::sqrt(fx * fx + fy * fy);
                mags[static_cast<size_t>(e)] = mag;
            }
        }
        double maxmag = 0.0;
        for (double v : mags) maxmag = std::max(maxmag, v);
        if (maxmag <= 0.0) maxmag = 1.0;
        png::Canvas c(800, 570);
        c.rect(45, 62, 755, 470, png::rgb(150, 158, 170), 1);
        draw_faces(c, ctx.faces, {}, pts, proj, nullptr, 0, 1, true, png::rgb(170, 178, 190));
        // Element centroids aligned with quads then T10 (2D thermal Q4 / 3D T10 only).
        double diag = proj.model_diag(pts);
        for (size_t e = 0; e < flux3.size(); ++e) {
            Node cen{0, 0, 0};
            bool have = false;
            if (is3d) {
                if (e < static_cast<size_t>(m.num_tet10s())) {
                    const auto& el = m.tet10_elements[e];
                    for (int k = 0; k < 4; ++k) { const auto& nd = m.nodes[static_cast<size_t>(el[k])]; cen.x += nd.x; cen.y += nd.y; cen.z += nd.z; }
                    cen.x /= 4; cen.y /= 4; cen.z /= 4; have = true;
                }
            } else if (e < static_cast<size_t>(m.num_quads())) {
                const auto& el = m.quad_elements[e];
                for (int k = 0; k < 4; ++k) { const auto& nd = m.nodes[static_cast<size_t>(el[k])]; cen.x += nd.x; cen.y += nd.y; cen.z += nd.z; }
                cen.x /= 4; cen.y /= 4; cen.z /= 4; have = true;
            }
            if (!have) continue;
            int cx, cy;
            proj.project(cen, cx, cy);
            double px, py;
            proj.dir_to_pixels(flux3[e][0], flux3[e][1], flux3[e][2], px, py);
            double l = std::sqrt(px * px + py * py);
            if (l < 1e-15) continue;
            double frac = mags[e] / maxmag;
            double len = std::max(3.0, 32.0 * frac);
            int x2 = cx + static_cast<int>(std::lround(px / l * len));
            int y2 = cy + static_cast<int>(std::lround(py / l * len));
            png::RGB col = png::colormap(frac, 0);
            c.line(cx, cy, x2, y2, col, 2);
            double ux = (x2 - cx) / std::max(1.0, len), uy = (y2 - cy) / std::max(1.0, len);
            int hx = static_cast<int>(std::lround(-ux * 6 - uy * 3));
            int hy = static_cast<int>(std::lround(-uy * 6 + ux * 3));
            c.line(x2, y2, x2 + hx, y2 + hy, col, 2);
            c.line(x2, y2, x2 - hx, y2 - hy, col, 2);
        }
        draw_bc_symbols(c, job, m, pts, proj);
        FinishOpts fo;
        fo.title = "HEAT FLUX VECTORS"; fo.units = "W/M2";
        fo.source_field = "heat_flux"; fo.run_name = run_name;
        fo.min_text = fmt(0.0); fo.max_text = fmt(maxmag);
        fo.deform_text = "NONE (UNDEFORMED)";
        fo.colorbar = true; fo.min_val = 0.0; fo.max_val = maxmag;
        fo.extra_line = "ARROW LENGTH PROPORTIONAL TO FLUX MAGNITUDE";
        finish_and_write(plot_path(run_dir, "plots/heat_flux_vectors.png"), c, fo);
        add_generated(man, "heat_flux_vectors", "HEAT FLUX VECTORS",
                      "plots/heat_flux_vectors.png", "W/M2", 0.0, maxmag, 0.0,
                      "heat_flux", run_name,
                      "Heat flux vectors at element centroids; maximum magnitude " + fmt(maxmag) + " W/m2");
    }
    // boundary loads / conditions plot
    {
        png::Canvas c(800, 570);
        c.rect(45, 62, 755, 470, png::rgb(150, 158, 170), 1);
        draw_faces(c, ctx.faces, {}, pts, proj, nullptr, 0, 1, true, png::rgb(90, 100, 120));
        draw_bc_symbols(c, job, m, pts, proj);
        FinishOpts fo;
        fo.title = "THERMAL BOUNDARY CONDITIONS"; fo.units = "N/A";
        fo.source_field = "temperature and heat flux conditions from job";
        fo.run_name = run_name; fo.deform_text = "NONE (UNDEFORMED)";
        fo.extra_line = "YELLOW TRIANGLES: PRESCRIBED TEMPERATURE | GREEN ARROWS: NODAL HEAT FLUX";
        finish_and_write(plot_path(run_dir, "plots/boundary_loads.png"), c, fo);
        add_generated(man, "boundary_loads", "THERMAL BOUNDARY CONDITIONS",
                      "plots/boundary_loads.png", "N/A", 0.0, 0.0, 0.0,
                      "temperature and heat flux conditions from job", run_name,
                      "Thermal boundary condition symbols at resolved model locations");
    }
    {
        json::Value r = json::Value::object();
        r.set("id", json::Value::string("convergence_plot"));
        r.set("title", json::Value::string("MESH CONVERGENCE"));
        r.set("reason", json::Value::string("no mesh family or convergence study data in this single-mesh run"));
        r.set("data_file", json::Value::string(""));
        man.recommended.push(std::move(r));
        json::Value v = json::Value::object();
        v.set("id", json::Value::string("verification_history"));
        v.set("title", json::Value::string("RESIDUAL OR ENERGY HISTORY"));
        v.set("reason", json::Value::string("iteration history is not recorded in this run; verification.json stores final metrics"));
        v.set("data_file", json::Value::string("verification.json"));
        man.recommended.push(std::move(v));
    }
    return man;
}

}  // namespace plots
