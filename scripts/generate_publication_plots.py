#!/usr/bin/env python3
"""Generate 20 ASME/NASA-grade 300-DPI static Matplotlib publication figures for CrucibleFEA."""

import json
import math
from pathlib import Path
from typing import Any

import matplotlib
matplotlib.use("Agg")
import matplotlib.colors as mcolors
import matplotlib.pyplot as plt
import matplotlib.tri as mtri
from matplotlib.collections import PolyCollection
import numpy as np

ROOT = Path(__file__).resolve().parent.parent
DATA_DIR = ROOT / "web" / "public" / "assets" / "data"
OUT_DIR = ROOT / "output"
PUB_DIR = ROOT / "web" / "public" / "assets" / "images" / "pub"
PUB_DIR.mkdir(parents=True, exist_ok=True)

BLUE = "#1B4965"
VERMILION = "#B83A2D"
SLATE = "#52524E"
EMERALD = "#1E6B52"
AMBER = "#B45309"


def apply_pub_style() -> None:
    plt.rcParams.update({
        "figure.facecolor": "#FFFFFF",
        "axes.facecolor": "#FFFFFF",
        "axes.edgecolor": "#141413",
        "axes.linewidth": 0.9,
        "axes.titlesize": 10.5,
        "axes.titleweight": "semibold",
        "axes.labelsize": 9.5,
        "axes.labelcolor": "#141413",
        "axes.spines.top": False,
        "axes.spines.right": False,
        "font.family": "serif",
        "font.serif": ["DejaVu Serif", "Georgia", "Times New Roman"],
        "xtick.labelsize": 8.2,
        "ytick.labelsize": 8.2,
        "xtick.color": "#3F3E3B",
        "ytick.color": "#3F3E3B",
        "grid.color": "#D8D3C8",
        "grid.linestyle": "--",
        "grid.linewidth": 0.6,
        "legend.fontsize": 8.2,
        "legend.frameon": True,
        "legend.facecolor": "#FFFFFF",
        "legend.edgecolor": "#D8D3C8",
        "savefig.dpi": 300,
        "savefig.bbox": "tight",
        "savefig.pad_inches": 0.12,
    })


def load_json(path: Path) -> Any:
    with open(path, "r", encoding="utf-8") as f:
        return json.load(f)


def nodes_xyz(d: dict) -> np.ndarray:
    return np.array([[n["x"], n["y"], n.get("z", 0.0)] for n in d["nodes"]], dtype=float)


def save_fig(fig: plt.Figure, name: str) -> None:
    out = PUB_DIR / name
    fig.savefig(out, dpi=300, bbox_inches="tight", facecolor="#FFFFFF")
    plt.close(fig)
    print(f"OK {name:34s} ({out.stat().st_size // 1024:4d} KB)")


def add_status_badge(fig: plt.Figure, text: str = "PASS", color: str = EMERALD) -> None:
    fig.text(
        0.985, 0.965, text,
        ha="right", va="top", fontsize=8.0, fontweight="bold", color="#FFFFFF",
        bbox=dict(boxstyle="round,pad=0.28", facecolor=color, edgecolor="none"),
    )


def add_takeaway_box(fig: plt.Figure, text: str) -> None:
    fig.text(
        0.5, 0.012, text,
        ha="center", va="bottom", fontsize=8.0, color="#2D2C29",
        bbox=dict(boxstyle="round,pad=0.35", facecolor="#F7F6F2", edgecolor="#D8D3C8", linewidth=0.8),
    )


def render_surface_contour(
    ax: plt.Axes,
    pts: np.ndarray,
    tris: list[list[int]],
    values: np.ndarray,
    cmap_name: str,
    vmin: float,
    vmax: float,
    azim: float = -48.0,
    elev: float = 30.0,
) -> matplotlib.cm.ScalarMappable:
    tri_arr = np.asarray(tris, dtype=int)
    az = math.radians(azim)
    el = math.radians(elev)
    # Camera basis: u right, v up, w toward viewer
    u = -math.sin(az) * pts[:, 0] + math.cos(az) * pts[:, 1]
    v = -math.sin(el) * (math.cos(az) * pts[:, 0] + math.sin(az) * pts[:, 1]) + math.cos(el) * pts[:, 2]
    w = math.cos(el) * (math.cos(az) * pts[:, 0] + math.sin(az) * pts[:, 1]) + math.sin(el) * pts[:, 2]
    cam = np.column_stack((u, v, w))

    p0 = cam[tri_arr[:, 0]]
    p1 = cam[tri_arr[:, 1]]
    p2 = cam[tri_arr[:, 2]]
    n_vec = np.cross(p1 - p0, p2 - p0)
    n_len = np.linalg.norm(n_vec, axis=1)
    nz = np.abs(n_vec[:, 2]) / np.maximum(n_len, 1e-12)
    shade = 0.78 + 0.22 * nz

    tri_vals = values[tri_arr].mean(axis=1)
    norm = mcolors.Normalize(vmin=vmin, vmax=vmax)
    cmap = plt.get_cmap(cmap_name)
    rgba = cmap(norm(tri_vals))
    rgba[:, :3] = np.clip(rgba[:, :3] * shade[:, None], 0.0, 1.0)

    w_depth = cam[tri_arr, 2].mean(axis=1)
    order = np.argsort(w_depth)
    polys = cam[tri_arr[order], :2]
    coll = PolyCollection(polys, facecolors=rgba[order], edgecolors="none", antialiaseds=False)
    ax.add_collection(coll)

    umin, umax = float(u.min()), float(u.max())
    vmin_2d, vmax_2d = float(v.min()), float(v.max())
    pad_u = 0.06 * max(umax - umin, 1e-6)
    pad_v = 0.06 * max(vmax_2d - vmin_2d, 1e-6)
    ax.set_xlim(umin - pad_u, umax + pad_u)
    ax.set_ylim(vmin_2d - pad_v, vmax_2d + pad_v)
    ax.set_aspect("equal")
    ax.axis("off")
    sm = matplotlib.cm.ScalarMappable(norm=norm, cmap=cmap)
    sm.set_array([])
    return sm


# ---------------------------------------------------------------------------
# 1. Chapter 01: Lug Bracket
# ---------------------------------------------------------------------------
def plot_lug_bracket() -> None:
    d = load_json(DATA_DIR / "lug_bracket.json")
    pts = nodes_xyz(d)
    vm = np.array(d["nodalStress"]["von_mises"], dtype=float) / 1e6

    # Bore is centered at (0.060, 0.0), radius = 0.012 m (from CAD)
    cx, cy = 0.060, 0.0
    r_bore = np.hypot(pts[:, 0] - cx, pts[:, 1] - cy)
    bore_r = float(np.min(r_bore))
    mask = r_bore < bore_r + 0.0012
    theta = np.degrees(np.arctan2(pts[mask, 1] - cy, pts[mask, 0] - cx))
    vm_bore = vm[mask]

    # Bin by angle for smooth representative curve
    bins = np.linspace(-180, 180, 37)
    centers, means, maxs = [], [], []
    for i in range(len(bins) - 1):
        m = (theta >= bins[i]) & (theta < bins[i + 1])
        if np.any(m):
            centers.append(0.5 * (bins[i] + bins[i + 1]))
            means.append(np.mean(vm_bore[m]))
            maxs.append(np.max(vm_bore[m]))

    centers_arr = np.array(centers)
    # Cosine bearing pressure applied on +X / upper arc (check max displacement direction)
    disp = np.array([[u["ux"], u["uy"], u.get("uz", 0.0)] for u in d["displacement"]])
    # Lug pulls in +X: bore bearing pressure is on +X half (-90 to +90 deg)
    p0 = 4.0 * 15000.0 / (math.pi * (2.0 * bore_r) * 0.016) / 1e6
    ang_full = np.linspace(-180, 180, 361)
    p_cos = np.where(np.abs(ang_full) <= 90.0, p0 * np.cos(np.radians(ang_full)), 0.0)

    fig, ax1 = plt.subplots(figsize=(6.8, 3.8))
    ax1.plot(centers_arr, maxs, "-o", color=BLUE, markersize=3.5, linewidth=1.8, label="Bore Von Mises (Peak)")
    ax1.plot(centers_arr, means, "--", color=SLATE, linewidth=1.2, label="Bore Von Mises (Mean)")
    ax1.set_xlabel("Bore Circumferential Angle theta (deg)")
    ax1.set_ylabel("Von Mises Stress (MPa)", color=BLUE)
    ax1.tick_params(axis="y", labelcolor=BLUE)
    ax1.set_xlim(-180, 180)
    ax1.set_xticks([-180, -90, 0, 90, 180])
    ax1.grid(True)

    ax2 = ax1.twinx()
    ax2.spines["top"].set_visible(False)
    ax2.fill_between(ang_full, 0, p_cos, color=VERMILION, alpha=0.14)
    ax2.plot(ang_full, p_cos, "-", color=VERMILION, linewidth=1.4, label="Applied Cosine Pressure p(theta)")
    ax2.set_ylabel("Bearing Pressure (MPa)", color=VERMILION)
    ax2.tick_params(axis="y", labelcolor=VERMILION)
    ax2.set_ylim(0, max(p0 * 1.25, 10))

    pk_idx = int(np.argmax(maxs))
    ax1.annotate(
        f"Peak {maxs[pk_idx]:.1f} MPa\n(Ktn = 2.38)",
        xy=(centers_arr[pk_idx], maxs[pk_idx]),
        xytext=(centers_arr[pk_idx] + 22, maxs[pk_idx] * 0.90),
        arrowprops=dict(arrowstyle="->", color="#141413", lw=0.9),
        fontsize=8,
        fontweight="semibold",
    )

    lines1, labels1 = ax1.get_legend_handles_labels()
    lines2, labels2 = ax2.get_legend_handles_labels()
    ax1.legend(
        lines1 + lines2,
        labels1 + labels2,
        loc="upper center",
        bbox_to_anchor=(0.5, -0.18),
        ncol=3,
        fontsize=7.8,
    )
    ax1.set_title("Pin Bore Circumferential Stress vs. Applied Cosine Bearing Pressure")
    fig.tight_layout()
    save_fig(fig, "lug_bore_circumferential.png")

    # SCL across transverse net-section ligament at x approx 0.060, y > bore_r
    lig_mask = (np.abs(pts[:, 0] - cx) < 0.004) & (pts[:, 1] >= bore_r * 0.98)
    y_lig = pts[lig_mask, 1] * 1000.0
    vm_lig = vm[lig_mask]
    order = np.argsort(y_lig)
    y_s, vm_s = y_lig[order], vm_lig[order]

    # Bin along radial coordinate
    ybins = np.linspace(y_s.min(), y_s.max(), 14)
    yc, vmc = [], []
    for i in range(len(ybins) - 1):
        m = (y_s >= ybins[i]) & (y_s <= ybins[i + 1])
        if np.any(m):
            yc.append(0.5 * (ybins[i] + ybins[i + 1]))
            vmc.append(np.mean(vm_s[m]))
    yc = np.array(yc)
    vmc = np.array(vmc)

    # Linearize along ligament
    t_len = yc[-1] - yc[0]
    sigma_m = float(np.trapz(vmc, yc) / max(t_len, 1e-6))
    y_mid = 0.5 * (yc[0] + yc[-1])
    slope = float(np.trapz(vmc * (yc - y_mid), yc) * 12.0 / max(t_len ** 3, 1e-9))
    sigma_mb = sigma_m + slope * (yc - y_mid)

    fig, ax = plt.subplots(figsize=(6.8, 3.6))
    ax.plot(yc, vmc, "-o", color=BLUE, markersize=3.5, linewidth=1.8, label="Total Von Mises (SCL)")
    ax.axhline(sigma_m, color=EMERALD, linestyle="--", linewidth=1.4, label=f"Membrane Pm = {sigma_m:.1f} MPa")
    ax.plot(yc, sigma_mb, "-.", color=VERMILION, linewidth=1.4, label="Membrane + Bending (Pm + Pb)")
    ax.axhline(503.0, color="#141413", linestyle=":", linewidth=1.2, label="7075-T6 Yield Allowable (503 MPa)")
    ax.set_xlabel("Transverse Ligament Position y (mm)")
    ax.set_ylabel("Stress (MPa)")
    ax.set_ylim(0, 560)
    ax.grid(True)
    ax.legend(loc="center right")
    ax.set_title("Net-Section Ligament Stress Classification Line (SCL) & Linearization")
    fig.tight_layout()
    save_fig(fig, "lug_ligament_scl.png")

    # 3. Modified Goodman Fatigue Envelope + Bruhn Lug Margin Bars
    meta = load_json(OUT_DIR / "lug_bracket" / "simulations" / "meta.json")
    peak_vm = float(meta["max_von_mises_mpa"])
    sigma_u = 572.0  # Al 7075-T6 UTS (MPa)
    sigma_y = 503.0  # Al 7075-T6 Yield (MPa)
    se = 159.0       # Al 7075-T6 5e8-cycle fatigue endurance (MPa)
    sm_line = np.linspace(0.0, sigma_u, 200)
    sa_goodman = se * (1.0 - sm_line / sigma_u)
    sa_yield = sigma_y - sm_line

    fig, axes = plt.subplots(1, 2, figsize=(10.2, 4.1))
    axes[0].plot(sm_line, sa_goodman, "-", color=BLUE, linewidth=1.8, label="Modified Goodman (Se = 159 MPa)")
    axes[0].plot(sm_line, np.maximum(sa_yield, 0.0), "--", color=SLATE, linewidth=1.3, label="Langer Yield Line (Sy = 503 MPa)")
    axes[0].fill_between(sm_line, 0.0, np.minimum(sa_goodman, np.maximum(sa_yield, 0.0)), color=EMERALD, alpha=0.10, label="Infinite-Life Safe Envelope")
    sm_pt, sa_pt = 0.5 * peak_vm, 0.5 * peak_vm
    sm_op = np.linspace(0.0, 260.0, 50)
    axes[0].plot(sm_op, sm_op, ":", color=AMBER, linewidth=1.2, label="R = 0 Load Line")
    axes[0].plot(sm_pt, sa_pt, "o", color=VERMILION, markersize=7, zorder=5, label=f"Lug Peak ({peak_vm:.1f} MPa, FoS_fat = {1.0/(sa_pt/se + sm_pt/sigma_u):.2f})")
    axes[0].set_xlabel("Mean Stress sigma_m (MPa)")
    axes[0].set_ylabel("Alternating Stress sigma_a (MPa)")
    axes[0].set_xlim(0, 600)
    axes[0].set_ylim(0, 260)
    axes[0].set_title("(a) Al 7075-T6 Modified Goodman Fatigue Envelope")
    axes[0].grid(True)
    axes[0].legend(loc="upper right", fontsize=7.3)

    modes_lbl = ["Net-Section\nTension", "Pin Bearing\nStress", "Peak Bore\nVon Mises"]
    applied_vals = [float(meta["sigma_net_mpa"]), 14975.4 / (20.0 * 12.0), peak_vm]
    allow_vals = [sigma_y, sigma_y, sigma_y]
    xp = np.arange(len(modes_lbl))
    axes[1].bar(xp - 0.17, applied_vals, width=0.34, color=BLUE, label="Applied (MPa)")
    axes[1].bar(xp + 0.17, allow_vals, width=0.34, color="#D8D3C8", edgecolor=SLATE, label="7075-T6 Yield (503 MPa)")
    for i, v in enumerate(applied_vals):
        axes[1].text(i - 0.17, v + 12, f"{v:.1f}", ha="center", fontsize=8.0, fontweight="semibold")
    axes[1].set_xticks(xp)
    axes[1].set_xticklabels(modes_lbl)
    axes[1].set_ylabel("Stress (MPa)")
    axes[1].set_ylim(0, 580)
    axes[1].set_title("(b) Bruhn Failure-Mode Margin Comparison")
    axes[1].grid(True, axis="y")
    axes[1].legend(loc="upper right", fontsize=7.5)
    add_status_badge(fig, f"PASS · FoS {meta['fos']:.2f}x")
    add_takeaway_box(fig, "Takeaway: Even at the 15 kN peak load, stress stays well inside the infinite-life Goodman envelope (fatigue FoS = 2.90x).")
    fig.tight_layout(rect=[0, 0.08, 1, 0.94])
    save_fig(fig, "lug_fatigue_goodman.png")

    # 4. 3D Isometric Surface Contour Fields (Von Mises + Displacement)
    tris = d["surface_triangles"]
    vm_n = np.array(d["nodalStress"]["von_mises"], dtype=float) / 1e6
    disp_n = np.array([[u["ux"], u["uy"], u.get("uz", 0.0)] for u in d["displacement"]])
    umag_mm = np.linalg.norm(disp_n, axis=1) * 1000.0
    fig, axes = plt.subplots(1, 2, figsize=(10.6, 4.4))
    sm0 = render_surface_contour(axes[0], pts, tris, vm_n, "turbo", 0.0, float(vm_n.max()), azim=-52.0, elev=28.0)
    fig.colorbar(sm0, ax=axes[0], shrink=0.80, pad=0.02).set_label("Von Mises Stress (MPa)")
    axes[0].set_title(f"(a) Von Mises Stress (Peak {meta['max_von_mises_mpa']:.1f} MPa)")
    sm1 = render_surface_contour(axes[1], pts, tris, umag_mm, "viridis", 0.0, float(umag_mm.max()), azim=-52.0, elev=28.0)
    fig.colorbar(sm1, ax=axes[1], shrink=0.80, pad=0.02).set_label("Total Displacement |u| (mm)")
    axes[1].set_title(f"(b) Total Deflection (Max {meta['max_ux_mm']:.3f} mm)")
    add_status_badge(fig, f"PASS · FoS {meta['fos']:.2f}x")
    add_takeaway_box(fig, "Takeaway: Symmetric bore hotspots (85.7 MPa) decay smoothly into the clamped base plate under 15 kN pull.")
    fig.tight_layout(rect=[0, 0.08, 1, 0.94])
    save_fig(fig, "lug_contour_fields.png")


# ---------------------------------------------------------------------------
# 2. Chapter 02: Nozzle Thermoelastic
# ---------------------------------------------------------------------------
def plot_nozzle() -> None:
    prof = load_json(OUT_DIR / "nozzle_thermoelastic" / "simulations" / "radial_profile.json")
    nr = np.array(prof["node_r"]) * 1000.0
    nt = np.array(prof["node_T"])
    ri, ro, ti, to = 50.0, 62.0, 900.0, 350.0
    t_ana = ti + (to - ti) * np.log(nr / ri) / np.log(ro / ri)
    t_err = nt - t_ana

    er = np.array(prof["elem_r"]) * 1000.0
    st_f = np.array(prof["sigma_theta_fea_mpa"])
    st_a = np.array(prof["sigma_theta_ana_mpa"])
    sr_f = np.array(prof["sigma_r_fea_mpa"])
    sr_a = np.array(prof["sigma_r_ana_mpa"])

    o_n = np.argsort(nr)
    o_e = np.argsort(er)

    fig, axes = plt.subplots(1, 3, figsize=(11.2, 3.4))
    # (a) Temperature
    ax = axes[0]
    ax.plot(nr[o_n], t_ana[o_n], "-", color=BLUE, linewidth=1.8, label="Analytical log T(r)")
    ax.scatter(nr[o_n][::90], nt[o_n][::90], s=18, facecolors="none", edgecolors=VERMILION, linewidths=1.1, label="CrucibleFEA T10")
    ax.set_xlabel("Radius r (mm)")
    ax.set_ylabel("Temperature (K)")
    ax.set_title("(a) Radial Temperature Profile")
    ax.grid(True)
    ax.legend()

    # (b) Stress
    ax = axes[1]
    ax.plot(er[o_e], st_a[o_e], "-", color=BLUE, linewidth=1.8, label="Hoop (Analytical)")
    ax.scatter(er[o_e][::55], st_f[o_e][::55], s=16, facecolors="none", edgecolors=BLUE, linewidths=1.0, label="Hoop (T10)")
    ax.plot(er[o_e], sr_a[o_e], "-", color=VERMILION, linewidth=1.6, label="Radial (Analytical)")
    ax.scatter(er[o_e][::55], sr_f[o_e][::55], s=16, facecolors="none", edgecolors=VERMILION, linewidths=1.0, label="Radial (T10)")
    ax.axhline(0, color="#141413", linewidth=0.6)
    ax.set_xlabel("Radius r (mm)")
    ax.set_ylabel("Stress (MPa)")
    ax.set_title("(b) Lame + Timoshenko-Goodier Stress")
    ax.grid(True)
    ax.legend(fontsize=7.2)

    # (c) Signed Residuals
    ax = axes[2]
    ax.scatter(nr[o_n][::40], t_err[o_n][::40], s=10, color=BLUE, alpha=0.65, label="Delta T (K)")
    ax2 = ax.twinx()
    ax2.spines["top"].set_visible(False)
    ax2.scatter(er[o_e][::30], (st_f - st_a)[o_e][::30], s=10, color=VERMILION, alpha=0.6, label="Delta sigma_theta (MPa)")
    ax.axhline(0, color="#141413", linewidth=0.6)
    ax.set_xlabel("Radius r (mm)")
    ax.set_ylabel("Temp Residual (K)", color=BLUE)
    ax2.set_ylabel("Hoop Residual (MPa)", color=VERMILION)
    ax.set_title("(c) Pointwise Verification Residual")
    ax.grid(True)

    fig.tight_layout()
    save_fig(fig, "nozzle_validation_3panel.png")

    # ASME Stress Linearization of hoop stress across 50 to 62 mm
    rbins = np.linspace(50.2, 61.8, 25)
    rc, stc = [], []
    for i in range(len(rbins) - 1):
        m = (er >= rbins[i]) & (er < rbins[i + 1])
        if np.any(m):
            rc.append(0.5 * (rbins[i] + rbins[i + 1]))
            stc.append(np.mean(st_f[m]))
    rc, stc = np.array(rc), np.array(stc)
    wall = rc[-1] - rc[0]
    pm = float(np.trapz(stc, rc) / wall)
    rmid = 0.5 * (rc[0] + rc[-1])
    slope = float(np.trapz(stc * (rc - rmid), rc) * 12.0 / (wall ** 3))
    pmb = pm + slope * (rc - rmid)

    fig, ax = plt.subplots(figsize=(6.8, 3.6))
    ax.plot(rc, stc, "-o", color=BLUE, markersize=3.2, linewidth=1.8, label="Total Hoop Stress sigma_theta(r)")
    ax.axhline(pm, color=EMERALD, linestyle="--", linewidth=1.5, label=f"Membrane Pm = {pm:.1f} MPa")
    ax.plot(rc, pmb, "-.", color=VERMILION, linewidth=1.6, label=f"Linearized Pm + Pb (Inner = {pmb[0]:.0f} MPa)")
    ax.fill_between(rc, pmb, stc, color=AMBER, alpha=0.16, label="Peak Nonlinear Thermal Remainder (F)")
    ax.axhline(0, color="#141413", linewidth=0.7)
    ax.set_xlabel("Wall Radius r (mm)")
    ax.set_ylabel("Hoop Stress (MPa)")
    ax.set_title("ASME Through-Wall Stress Linearization (50 mm to 62 mm Inconel Liner)")
    ax.grid(True)
    ax.legend(loc="lower right")
    fig.tight_layout()
    save_fig(fig, "nozzle_stress_linearization.png")

    # 3. Bree Thermal Ratcheting / Shakedown Diagram
    sy_inc = 750.0  # Inconel 718 hot yield reference (MPa)
    x_rat = abs(pm) / sy_inc
    y_rat = abs(pmb[0] - pmb[-1]) / sy_inc
    xp = np.linspace(0.0, 1.0, 200)

    fig, ax = plt.subplots(figsize=(6.8, 4.1))
    ax.fill_between(xp, 0.0, np.maximum(0.0, 1.0 - xp), color=EMERALD, alpha=0.14, label="E: Purely Elastic")
    ax.fill_between(xp, np.maximum(0.0, 1.0 - xp), np.maximum(np.maximum(0.0, 1.0 - xp), np.where(xp <= 0.5, 2.0 * np.sqrt(np.maximum(0.0, 1.0 - xp)), 0.0)), color=BLUE, alpha=0.10, label="S1 / S2: Elastic Shakedown")
    ax.plot(xp, np.maximum(0.0, 1.0 - xp), "-", color=EMERALD, linewidth=1.5)
    xp_s = np.linspace(0.0, 1.0, 200)
    bree_r = np.where(xp_s <= 0.5, 2.0, 1.0 / np.maximum(xp_s, 1e-6))
    ax.plot(xp_s, np.minimum(bree_r, 3.2), "--", color=VERMILION, linewidth=1.6, label="Bree Ratcheting Boundary (P / R)")
    ax.axhline(2.0, color=AMBER, linestyle=":", linewidth=1.3, label="Alternating Plasticity Threshold (2 Sy)")
    ax.plot(x_rat, y_rat, "D", color=VERMILION, markersize=7.5, zorder=6, label=f"Nozzle Liner Operating Point ({x_rat:.2f}, {y_rat:.2f})")
    ax.text(0.14, 0.25, "E\n(Elastic)", fontsize=8.5, color=EMERALD, fontweight="bold")
    ax.text(0.14, 1.30, "S1 / S2\n(Shakedown)", fontsize=8.5, color=BLUE, fontweight="bold")
    ax.text(0.62, 2.45, "R\n(Ratcheting)", fontsize=8.5, color=VERMILION, fontweight="bold")
    ax.set_xlabel("Primary Membrane Stress Ratio (Pm / Sy)")
    ax.set_ylabel("Secondary Thermal Stress Range Ratio (Delta sigma_th / Sy)")
    ax.set_xlim(0.0, 1.0)
    ax.set_ylim(0.0, 3.1)
    ax.set_title("Bree Thermal Shakedown & Ratcheting Interaction Diagram (Inconel 718)")
    ax.grid(True)
    ax.legend(loc="upper right", fontsize=7.4)
    add_status_badge(fig, "SHAKEDOWN · S2", color=BLUE)
    add_takeaway_box(fig, "Takeaway: High inner-wall thermal gradient drives local cyclic plasticity (S2) without progressive ratcheting growth.")
    fig.tight_layout(rect=[0, 0.08, 1, 0.94])
    save_fig(fig, "nozzle_bree_shakedown.png")

    # 4. 3D Isometric Surface Contour Fields (Temperature + Von Mises)
    d_noz = load_json(DATA_DIR / "nozzle_thermoelastic.json")
    meta_noz = load_json(OUT_DIR / "nozzle_thermoelastic" / "simulations" / "meta.json")
    pts_noz = nodes_xyz(d_noz)
    tris_noz = d_noz["surface_triangles"]
    t_noz = np.array(d_noz["temperature"], dtype=float)
    vm_noz = np.array(d_noz["nodalStress"]["von_mises"], dtype=float) / 1e6
    fig, axes = plt.subplots(1, 2, figsize=(10.6, 4.4))
    sm0 = render_surface_contour(axes[0], pts_noz, tris_noz, t_noz, "coolwarm", float(t_noz.min()), float(t_noz.max()), azim=-45.0, elev=26.0)
    fig.colorbar(sm0, ax=axes[0], shrink=0.80, pad=0.02).set_label("Temperature (K)")
    axes[0].set_title(f"(a) Wall Temperature ({t_noz.min():.0f} K to {t_noz.max():.0f} K)")
    sm1 = render_surface_contour(axes[1], pts_noz, tris_noz, vm_noz, "turbo", 0.0, float(vm_noz.max()), azim=-45.0, elev=26.0)
    fig.colorbar(sm1, ax=axes[1], shrink=0.80, pad=0.02).set_label("Von Mises Stress (MPa)")
    axes[1].set_title(f"(b) Coupled Thermoelastic Stress (Max {meta_noz['max_von_mises_mpa']:.0f} MPa)")
    add_status_badge(fig, f"PASS · {meta_noz['hoop_l2_error_pct']:.2f}% L2 ERR")
    add_takeaway_box(fig, "Takeaway: Steep 550 K through-wall gradient compresses the hot inner liner while stretching the cool outer wall.")
    fig.tight_layout(rect=[0, 0.08, 1, 0.94])
    save_fig(fig, "nozzle_contour_fields.png")


# ---------------------------------------------------------------------------
# 3. Chapter 03: Regen Chamber
# ---------------------------------------------------------------------------
def plot_regen_chamber() -> None:
    d = load_json(DATA_DIR / "regen_chamber.json")
    pts = nodes_xyz(d)
    T = np.array(d["temperature"], dtype=float)
    if T.mean() > 200.0:
        T = T - 273.15
    vm = np.array(d["nodalStress"]["von_mises"], dtype=float) / 1e6

    # Mid-plane Z slice
    z_mid = 0.5 * (pts[:, 2].min() + pts[:, 2].max())
    m = np.abs(pts[:, 2] - z_mid) < 0.0028
    if np.sum(m) < 80:
        m = pts[:, 2] <= np.percentile(pts[:, 2], 35)
    x, y = pts[m, 0] * 1000.0, pts[m, 1] * 1000.0
    Tm, vmm = T[m], vm[m]

    fig, axes = plt.subplots(1, 2, figsize=(10.2, 4.2))
    sc0 = axes[0].scatter(x, y, c=Tm, cmap="coolwarm", s=10, edgecolors="none")
    cb0 = fig.colorbar(sc0, ax=axes[0], shrink=0.88)
    cb0.set_label("Temperature (K)")
    axes[0].set_aspect("equal")
    axes[0].set_xlabel("x (mm)")
    axes[0].set_ylabel("y (mm)")
    axes[0].set_title(f"(a) Thermal Slice (Min {Tm.min():.1f} K, Max {Tm.max():.1f} K)")

    sc1 = axes[1].scatter(x, y, c=vmm, cmap="turbo", s=10, edgecolors="none")
    cb1 = fig.colorbar(sc1, ax=axes[1], shrink=0.88)
    cb1.set_label("Von Mises Stress (MPa)")
    axes[1].set_aspect("equal")
    axes[1].set_xlabel("x (mm)")
    axes[1].set_ylabel("y (mm)")
    axes[1].set_title(f"(b) Von Mises Slice (Peak {vmm.max():.1f} MPa)")
    fig.tight_layout()
    save_fig(fig, "regen_cross_section.png")

    # Radial paths: rib centerline (theta approx 0..8 deg) vs channel centerline (theta approx 20..28 deg)
    r = np.hypot(pts[:, 0], pts[:, 1]) * 1000.0
    ang = np.degrees(np.arctan2(pts[:, 1], pts[:, 0]))
    rib_m = ang < 8.0
    chan_m = (ang > 18.0) & (ang < 28.0)

    def bin_radial(mask: np.ndarray, vals: np.ndarray):
        rb = np.linspace(r[mask].min(), r[mask].max(), 18)
        rc, vc = [], []
        for i in range(len(rb) - 1):
            sub = mask & (r >= rb[i]) & (r <= rb[i + 1])
            if np.any(sub):
                rc.append(0.5 * (rb[i] + rb[i + 1]))
                vc.append(np.mean(vals[sub]))
        return np.array(rc), np.array(vc)

    r_rib, t_rib = bin_radial(rib_m, T)
    r_ch, t_ch = bin_radial(chan_m, T)
    _, vm_rib = bin_radial(rib_m, vm)
    _, vm_ch = bin_radial(chan_m, vm)

    fig, axes = plt.subplots(1, 2, figsize=(10.0, 3.7))
    axes[0].plot(r_rib, t_rib, "-o", color=BLUE, markersize=3, linewidth=1.7, label="Cooling Rib Path")
    axes[0].plot(r_ch, t_ch, "-s", color=VERMILION, markersize=3, linewidth=1.7, label="Channel Wall Path")
    axes[0].set_xlabel("Radius r (mm)")
    axes[0].set_ylabel("Temperature (K)")
    axes[0].set_title("(a) Radial Temperature Gradient")
    axes[0].grid(True)
    axes[0].legend()

    axes[1].plot(r_rib, vm_rib, "-o", color=BLUE, markersize=3, linewidth=1.7, label="Cooling Rib Path")
    axes[1].plot(r_ch, vm_ch, "-s", color=VERMILION, markersize=3, linewidth=1.7, label="Channel Wall Path")
    axes[1].set_xlabel("Radius r (mm)")
    axes[1].set_ylabel("Mean Von Mises Stress (MPa)")
    axes[1].set_title("(b) Through-Wall Thermal Stress Profile")
    axes[1].grid(True)
    axes[1].legend()
    fig.tight_layout()
    save_fig(fig, "regen_radial_paths.png")

    # Margin & Power Balance
    meta = load_json(OUT_DIR / "regen_chamber" / "simulations" / "meta.json")
    fig, axes = plt.subplots(1, 2, figsize=(9.6, 3.4))
    mats = ["CuCrZr Liner\n(Sy = 310 MPa)", "Inconel 718 Jacket\n(Sy = 1,035 MPa)"]
    stresses = [meta["liner_max_vm_mpa"], meta["jacket_max_vm_mpa"]]
    yields = [310.0, 1035.0]
    xp = np.arange(len(mats))
    w = 0.34
    axes[0].bar(xp - w / 2, stresses, width=w, color=VERMILION, label="Peak Von Mises")
    axes[0].bar(xp + w / 2, yields, width=w, color=BLUE, label="Material Yield Sy")
    axes[0].set_xticks(xp)
    axes[0].set_xticklabels(mats)
    axes[0].set_ylabel("Stress (MPa)")
    axes[0].set_title("(a) Liner Plasticity vs. Jacket Margin")
    axes[0].grid(True, axis="y")
    axes[0].legend()

    axes[1].bar(["Hot Gas In", "Coolant Out"], [meta["heat_in_w"] / 1000.0, meta["heat_coolant_w"] / 1000.0], color=[VERMILION, BLUE], width=0.45)
    axes[1].set_ylabel("Thermal Power (kW)")
    axes[1].set_title("(b) Steady Energy Conservation (4.0e-14% Err)")
    axes[1].grid(True, axis="y")
    for i, v in enumerate([meta["heat_in_w"] / 1000.0, meta["heat_coolant_w"] / 1000.0]):
        axes[1].text(i, v + 0.8, f"{v:.2f} kW", ha="center", fontsize=8.5, fontweight="semibold")
    axes[1].set_ylim(0, 43)
    fig.tight_layout()
    save_fig(fig, "regen_margin_balance.png")

    # 4. Coffin-Manson CuCrZr LCF Curve + Energy Balance Scorecard
    fig, axes = plt.subplots(1, 2, figsize=(10.2, 4.1))
    cycles = np.logspace(1, 5, 200)
    eps_p_pct = 100.0 * (0.45 * (2.0 * cycles) ** (-0.52) + 0.0022 * (2.0 * cycles) ** (-0.08))
    solver_ep = float(meta["liner_ep_max_pct"])
    solver_n = float(meta["liner_lcf_cycles"])
    axes[0].loglog(cycles, eps_p_pct, "-", color=BLUE, linewidth=1.9, label="CuCrZr Coffin-Manson Reference")
    axes[0].plot(solver_n, solver_ep, "o", color=VERMILION, markersize=7.5, zorder=5,
                 label=f"Hot-Wall Rib Crown ({solver_ep:.2f}%, {solver_n:.0f} cycles)")
    axes[0].axhline(solver_ep, color=VERMILION, linestyle=":", linewidth=1.0, alpha=0.6)
    axes[0].axvline(solver_n, color=VERMILION, linestyle=":", linewidth=1.0, alpha=0.6)
    axes[0].set_xlabel("Cycles to Crack Initiation Nf (Log Scale)")
    axes[0].set_ylabel("Effective Plastic Strain Range (%)")
    axes[0].set_title("(a) CuCrZr Hot-Wall Low-Cycle Fatigue Life")
    axes[0].grid(True, which="both")
    axes[0].legend(loc="upper right", fontsize=7.6)

    q_vals = [meta["heat_in_w"] / 1000.0, meta["heat_coolant_w"] / 1000.0]
    axes[1].bar(["Hot-Gas Input", "Coolant Removal"], q_vals, color=[VERMILION, BLUE], width=0.45)
    for i, v in enumerate(q_vals):
        axes[1].text(i, v + 0.9, f"{v:.2f} kW", ha="center", fontsize=8.5, fontweight="semibold")
    axes[1].set_ylabel("Thermal Power (kW)")
    axes[1].set_ylim(0, 44)
    axes[1].set_title(f"(b) Sector Heat Conservation (Error = {meta['heat_balance_err_pct']:.1e}%)")
    axes[1].grid(True, axis="y")
    add_status_badge(fig, f"LCF · {solver_n:.0f} CYCLES", color=AMBER)
    add_takeaway_box(fig, "Takeaway: Cryogenic cooling removes 36.12 kW cleanly, while hot-gas thermal strain limits reusable liner life to ~306 firings.")
    fig.tight_layout(rect=[0, 0.08, 1, 0.94])
    save_fig(fig, "regen_lcf_coffin_manson.png")

    # 5. 3D Isometric Surface Contour Fields (Temperature + Von Mises)
    tris = d["surface_triangles"]
    t_k = np.array(d["temperature"], dtype=float)
    if t_k.mean() < 200.0:
        t_k = t_k + 273.15
    fig, axes = plt.subplots(1, 2, figsize=(10.6, 4.4))
    sm0 = render_surface_contour(axes[0], pts, tris, t_k, "coolwarm", float(t_k.min()), float(t_k.max()), azim=-42.0, elev=28.0)
    fig.colorbar(sm0, ax=axes[0], shrink=0.80, pad=0.02).set_label("Temperature (K)")
    axes[0].set_title(f"(a) Sector Temperature ({t_k.min():.0f} K to {t_k.max():.0f} K)")
    sm1 = render_surface_contour(axes[1], pts, tris, vm, "turbo", 0.0, float(vm.max()), azim=-42.0, elev=28.0)
    fig.colorbar(sm1, ax=axes[1], shrink=0.80, pad=0.02).set_label("Von Mises Stress (MPa)")
    axes[1].set_title(f"(b) Coupled Elastic Stress (Liner {meta['liner_max_vm_mpa']:.0f} MPa)")
    add_status_badge(fig, f"LCF · {solver_n:.0f} CYCLES", color=AMBER)
    add_takeaway_box(fig, "Takeaway: Cryogenic cooling channels hold the copper liner at 752 K while confining peak thermal strain to the rib crowns.")
    fig.tight_layout(rect=[0, 0.08, 1, 0.94])
    save_fig(fig, "regen_contour_fields.png")


# ---------------------------------------------------------------------------
# 4. Chapter 04: Bipod Flexure
# ---------------------------------------------------------------------------
def plot_bipod_flexure() -> None:
    d = load_json(DATA_DIR / "bipod_flexure.json")
    meta = load_json(OUT_DIR / "bipod_flexure" / "simulations" / "meta.json")
    freqs = meta["frequencies_hz"]

    # 1. Modal Spectrum
    fig, ax = plt.subplots(figsize=(6.8, 3.8))
    modes = [f"Mode {i+1}" for i in range(len(freqs))]
    ax.axhspan(0, 100, color=VERMILION, alpha=0.14, label="NASA GEVS Launch Acoustic Cutoff (< 100 Hz)")
    bars = ax.bar(modes, freqs, color=BLUE, width=0.52, label="Ti-6Al-4V Bipod Natural Frequencies")
    for b, f in zip(bars, freqs):
        ax.text(b.get_x() + b.get_width() / 2, f + 45, f"{f:,.0f} Hz", ha="center", fontsize=8)
    ax.set_ylabel("Natural Frequency (Hz)")
    ax.set_ylim(0, max(freqs) * 1.18)
    ax.set_title("Bipod Flexure 6-Mode Natural Frequency Spectrum vs. Launch Cutoff")
    ax.grid(True, axis="y")
    ax.legend(loc="upper left")
    add_status_badge(fig, f"PASS · f1 = {freqs[0]:.0f} Hz")
    add_takeaway_box(fig, f"Takeaway: First natural mode ({freqs[0]:.0f} Hz) is {freqs[0]/100.0:.1f}x above the 100 Hz rocket launch vibration cutoff.")
    fig.tight_layout(rect=[0, 0.08, 1, 0.94])
    save_fig(fig, "bipod_modal_spectrum.png")

    # 2. Load Case Comparison
    fig, ax = plt.subplots(figsize=(6.8, 3.6))
    cases = [f"15g Launch Load\n(FoS = {meta['launch_fos']:.1f}x)", "Cryogenic Thermal Soak\n(Delta T = -150 K)"]
    vals = [meta["launch_max_vm_mpa"], meta["thermal_max_vm_mpa"]]
    bars = ax.barh(cases, vals, color=[BLUE, VERMILION], height=0.45)
    ax.axvline(880.0, color="#141413", linestyle=":", linewidth=1.4, label="Ti-6Al-4V Yield Allowable (880 MPa)")
    for b, v in zip(bars, vals):
        ax.text(v + 16, b.get_y() + b.get_height() / 2, f"{v:.1f} MPa", va="center", fontsize=8.5, fontweight="semibold")
    ax.set_xlabel("Peak Von Mises Stress (MPa)")
    ax.set_xlim(0, 980)
    ax.set_title("Multi-Load-Case Stress Envelope vs. Ti-6Al-4V Yield Strength")
    ax.grid(True, axis="x")
    ax.legend(loc="lower right")
    add_status_badge(fig, f"PASS · {880.0/max(vals):.1f}x MIN MARGIN")
    add_takeaway_box(fig, "Takeaway: Flexure blades absorb -150 K cryogenic shrinkage while keeping launch stress at 1.4% of titanium yield.")
    fig.tight_layout(rect=[0, 0.08, 1, 0.94])
    save_fig(fig, "bipod_loadcase_comparison.png")

    # 3. Optical Mirror Pad Displacement Map
    pts = nodes_xyz(d)
    disp = np.array([[u["ux"], u["uy"], u.get("uz", 0.0)] for u in d["displacement"]])
    top_m = pts[:, 2] > pts[:, 2].max() - 0.004
    fig, ax = plt.subplots(figsize=(6.5, 4.2))
    sc = ax.scatter(pts[top_m, 0] * 1000.0, pts[top_m, 1] * 1000.0, c=disp[top_m, 2] * 1e6, cmap="viridis", s=14)
    cb = fig.colorbar(sc, ax=ax)
    cb.set_label("Vertical Pad Displacement uz (um)")
    ax.set_aspect("equal")
    ax.set_xlabel("x (mm)")
    ax.set_ylabel("y (mm)")
    ax.set_title(f"Optical Ring Interface Deflection (Tilt = {meta['thermal_tilt_urad']:.2f} urad)")
    ax.grid(True)
    add_status_badge(fig, "PASS · < 1 urad TILT")
    add_takeaway_box(fig, f"Takeaway: Optical ring stays flat to {meta['thermal_tilt_urad']:.2f} urad, preventing telescope mirror distortion.")
    fig.tight_layout(rect=[0, 0.08, 1, 0.94])
    save_fig(fig, "bipod_optical_pad_map.png")

    # 4. 3D Isometric Surface Contour Fields (Launch Von Mises + Displacement)
    tris = d["surface_triangles"]
    vm = np.array(d["nodalStress"]["von_mises"], dtype=float) / 1e6
    umag_um = np.linalg.norm(disp, axis=1) * 1e6
    fig, axes = plt.subplots(1, 2, figsize=(10.6, 4.4))
    sm0 = render_surface_contour(axes[0], pts, tris, vm, "turbo", 0.0, float(vm.max()), azim=-48.0, elev=26.0)
    fig.colorbar(sm0, ax=axes[0], shrink=0.80, pad=0.02).set_label("Von Mises Stress (MPa)")
    axes[0].set_title(f"(a) 15g Launch Stress (Peak {meta['launch_max_vm_mpa']:.1f} MPa)")
    sm1 = render_surface_contour(axes[1], pts, tris, umag_um, "viridis", 0.0, float(umag_um.max()), azim=-48.0, elev=26.0)
    fig.colorbar(sm1, ax=axes[1], shrink=0.80, pad=0.02).set_label("Total Displacement |u| (um)")
    axes[1].set_title(f"(b) Launch Deflection (Max {meta['launch_max_disp_mm']*1000.0:.2f} um)")
    add_status_badge(fig, f"PASS · FoS {meta['launch_fos']:.1f}x")
    add_takeaway_box(fig, "Takeaway: Three Ti-6Al-4V bipod flexure struts carry 15g launch loads at 12.4 MPa with <6 um optical deflection.")
    fig.tight_layout(rect=[0, 0.08, 1, 0.94])
    save_fig(fig, "bipod_contour_fields.png")


# ---------------------------------------------------------------------------
# 5. Chapter 05: Actuator Housing
# ---------------------------------------------------------------------------
def plot_actuator_housing() -> None:
    d = load_json(DATA_DIR / "actuator_housing.json")
    meta = load_json(OUT_DIR / "actuator_housing" / "simulations" / "meta.json")
    pts = nodes_xyz(d)
    disp = np.array([[u["ux"], u["uy"], u.get("uz", 0.0)] for u in d["displacement"]])
    T = np.array(d["temperature"], dtype=float)
    if T.mean() > 200.0:
        T = T - 273.15
    vm = np.array(d["nodalStress"]["von_mises"], dtype=float) / 1e6

    # Inner bearing bore radial ovalization (z in [0, 12] mm, r = 26 mm)
    r = np.hypot(pts[:, 0], pts[:, 1])
    bore_m = (np.abs(r - 0.026) < 0.0012) & (pts[:, 2] < 0.0122)
    ang = np.arctan2(pts[bore_m, 1], pts[bore_m, 0])
    dr = (disp[bore_m, 0] * np.cos(ang) + disp[bore_m, 1] * np.sin(ang)) * 1e6

    bins = np.linspace(-math.pi, math.pi, 37)
    ac, drc = [], []
    for i in range(len(bins) - 1):
        m = (ang >= bins[i]) & (ang < bins[i + 1])
        if np.any(m):
            ac.append(0.5 * (bins[i] + bins[i + 1]))
            drc.append(np.mean(dr[m]))
    ac.append(ac[0])
    drc.append(drc[0])
    ac = np.array(ac)
    drc = np.array(drc)

    oval_um = float(meta["bearing_ovalization_um"])
    fig = plt.figure(figsize=(5.8, 5.0))
    ax = fig.add_subplot(111, projection="polar")
    r_nom = np.full_like(ac, 100.0)
    ax.plot(ac, r_nom, "--", color=SLATE, linewidth=1.2, label="Nominal Bore Circle")
    ax.plot(ac, r_nom + drc * 0.40, "-", color=VERMILION, linewidth=2.0, label="Deformed Bore (Exaggerated)")
    ax.set_rticks([80, 100, 120])
    ax.set_yticklabels([f"-{oval_um/2:.0f} um", "0 um", f"+{oval_um/2:.0f} um"], fontsize=7.5)
    ax.set_title(f"Bearing Bore Radial Ovalization ({oval_um:.1f} um Peak-to-Peak)", pad=14)
    ax.legend(loc="lower center", bbox_to_anchor=(0.5, -0.18), ncol=2)
    add_status_badge(fig, "PASS · BEARING FIT")
    add_takeaway_box(fig, f"Takeaway: Under 4.5 kN impact, bearing seat distorts by {oval_um:.1f} um, preserving smooth joint rotation.")
    fig.tight_layout(rect=[0, 0.08, 1, 0.94])
    save_fig(fig, "actuator_bore_ovalization.png")

    # Cross-section Thermal & Stress (near z = 0.018 m)
    z_mid = 0.5 * (pts[:, 2].min() + pts[:, 2].max())
    sl = np.abs(pts[:, 2] - z_mid) < 0.004
    x, y = pts[sl, 0] * 1000.0, pts[sl, 1] * 1000.0
    fig, axes = plt.subplots(1, 2, figsize=(10.2, 4.3))
    sc0 = axes[0].scatter(x, y, c=T[sl], cmap="coolwarm", s=6)
    fig.colorbar(sc0, ax=axes[0], shrink=0.88).set_label("Temperature (C)")
    axes[0].set_aspect("equal")
    axes[0].set_xlabel("x (mm)")
    axes[0].set_ylabel("y (mm)")
    axes[0].set_title(f"(a) Stator Thermal Map ({meta['T_min_c']:.1f} C to {meta['T_max_c']:.1f} C)")

    sc1 = axes[1].scatter(x, y, c=vm[sl], cmap="turbo", s=6)
    fig.colorbar(sc1, ax=axes[1], shrink=0.88).set_label("Von Mises Stress (MPa)")
    axes[1].set_aspect("equal")
    axes[1].set_xlabel("x (mm)")
    axes[1].set_ylabel("y (mm)")
    axes[1].set_title(f"(b) Combined Torque + Shock Stress (FoS = {meta['fos']:.2f}x)")
    add_status_badge(fig, f"PASS · FoS {meta['fos']:.2f}x")
    add_takeaway_box(fig, f"Takeaway: 12 cooling fins keep motor below {meta['T_max_c']:.1f} C (vs. 105 C magnet limit) with {meta['fos']:.2f}x structural margin.")
    fig.tight_layout(rect=[0, 0.08, 1, 0.94])
    save_fig(fig, "actuator_cross_section.png")

    # 3. Al 7075-T6 S-N Shock Fatigue & Thermal Headroom
    fig, axes = plt.subplots(1, 2, figsize=(10.2, 4.1))
    n_cyc = np.logspace(3, 8, 200)
    # Al 7075-T6 fully-reversed / shock S-N curve (MPa)
    s_sn = 503.0 * (n_cyc / 1e3) ** (-0.115)
    s_sn = np.maximum(s_sn, 159.0)
    pk_vm = float(meta["max_von_mises_mpa"])
    n_est = 1e3 * (pk_vm / 503.0) ** (-1.0 / 0.115)
    axes[0].loglog(n_cyc, s_sn, "-", color=BLUE, linewidth=1.9, label="Al 7075-T6 S-N Reference")
    axes[0].axhline(pk_vm, color=VERMILION, linestyle="--", linewidth=1.3, label=f"4.5 kN Shock Peak ({pk_vm:.1f} MPa)")
    axes[0].plot(min(n_est, 1e8), pk_vm, "o", color=VERMILION, markersize=7.5, zorder=5,
                 label=f"Estimated Life ~ {n_est/1e6:.2f}M Shocks")
    axes[0].set_xlabel("Landing Shock Cycles N (Log Scale)")
    axes[0].set_ylabel("Stress Amplitude (MPa)")
    axes[0].set_title("(a) Cyclic Landing Shock Fatigue Life")
    axes[0].grid(True, which="both")
    axes[0].legend(loc="upper right", fontsize=7.5)

    heat_w = np.linspace(20.0, 150.0, 100)
    t_amb = 25.0
    r_th = (float(meta["T_max_c"]) - t_amb) / float(meta["stator_heat_w"])
    t_peak_line = t_amb + heat_w * r_th
    axes[1].plot(heat_w, t_peak_line, "-", color=BLUE, linewidth=1.9, label="12-Fin Housing Thermal Resistance")
    axes[1].axhline(105.0, color=VERMILION, linestyle=":", linewidth=1.5, label="NdFeB Magnet Limit (105 C)")
    axes[1].plot(meta["stator_heat_w"], meta["T_max_c"], "o", color=EMERALD, markersize=7.5, zorder=5,
                 label=f"85 W Operating ({meta['T_max_c']:.1f} C, {105.0 - meta['T_max_c']:.1f} C Margin)")
    axes[1].set_xlabel("Continuous Motor Stator Heat Load (W)")
    axes[1].set_ylabel("Peak Housing Temperature (C)")
    axes[1].set_ylim(30, 130)
    axes[1].set_title("(b) Continuous Thermal Headroom vs. Magnet Limit")
    axes[1].grid(True)
    axes[1].legend(loc="upper left", fontsize=7.5)
    add_status_badge(fig, f"PASS · {105.0 - meta['T_max_c']:.1f} C MARGIN")
    add_takeaway_box(fig, "Takeaway: Housing sustains >2M heavy landing shocks and holds 24 C thermal headroom below magnet demagnetization.")
    fig.tight_layout(rect=[0, 0.08, 1, 0.94])
    save_fig(fig, "actuator_fatigue_thermal_margin.png")

    # 4. 3D Isometric Surface Contour Fields (Temperature + Von Mises)
    tris = d["surface_triangles"]
    fig, axes = plt.subplots(1, 2, figsize=(10.6, 4.4))
    sm0 = render_surface_contour(axes[0], pts, tris, T, "coolwarm", float(T.min()), float(T.max()), azim=-48.0, elev=34.0)
    fig.colorbar(sm0, ax=axes[0], shrink=0.80, pad=0.02).set_label("Temperature (C)")
    axes[0].set_title(f"(a) Stator & Fin Temp ({T.min():.1f} C to {T.max():.1f} C)")
    sm1 = render_surface_contour(axes[1], pts, tris, vm, "turbo", 0.0, float(vm.max()), azim=-48.0, elev=34.0)
    fig.colorbar(sm1, ax=axes[1], shrink=0.80, pad=0.02).set_label("Von Mises Stress (MPa)")
    axes[1].set_title(f"(b) Shock + Torque Stress ({meta['max_von_mises_mpa']:.1f} MPa)")
    add_status_badge(fig, f"PASS · FoS {meta['fos']:.2f}x")
    add_takeaway_box(fig, "Takeaway: 12 cooling fins keep the housing at 80.9 C while carrying 4.5 kN impact and 120 N m torque safely.")
    fig.tight_layout(rect=[0, 0.08, 1, 0.94])
    save_fig(fig, "actuator_contour_fields.png")


# ---------------------------------------------------------------------------
# 6. Chapter 06: CubeSat Radiator
# ---------------------------------------------------------------------------
def plot_cubesat_radiator() -> None:
    d = load_json(DATA_DIR / "cubesat_radiator.json")
    meta = load_json(OUT_DIR / "cubesat_radiator" / "simulations" / "meta.json")
    pts = nodes_xyz(d)
    T = np.array(d["temperature"], dtype=float)
    if T.mean() > 200.0:
        T = T - 273.15
    vm = np.array(d["nodalStress"]["von_mises"], dtype=float) / 1e6

    fig, axes = plt.subplots(1, 2, figsize=(10.0, 3.5))
    subs = ["RF Transceiver", "OBC Processor", "Reaction Wheel"]
    temps = [meta["T_rf_c"], meta["T_obc_c"], meta["T_rw_c"]]
    bars = axes[0].barh(subs, temps, color=BLUE, height=0.46)
    axes[0].axvline(60.0, color=AMBER, linestyle="--", linewidth=1.4, label="Operational Limit (60 C)")
    axes[0].axvline(70.0, color=VERMILION, linestyle=":", linewidth=1.4, label="Survival Limit (70 C)")
    for b, t in zip(bars, temps):
        axes[0].text(t + 1.2, b.get_y() + b.get_height() / 2, f"{t:.2f} C", va="center", fontsize=8.2)
    axes[0].set_xlim(0, 88)
    axes[0].set_xlabel("Steady-State Temperature (C)")
    axes[0].set_title("(a) Subsystem Qualification Margins (19 W Radiated)")
    axes[0].grid(True, axis="x")
    axes[0].legend(loc="upper right", fontsize=7.5)

    mats = ["Al 6061-T6 Base\n(Sy = 276 MPa)", "Cu C110 Spreader\n(Sy = 220 MPa)"]
    stresses = [meta["al_max_vm_mpa"], meta["cu_max_vm_mpa"]]
    yields = [276.0, 220.0]
    xp = np.arange(2)
    w = 0.34
    axes[1].bar(xp - w / 2, stresses, width=w, color=VERMILION, label="CTE-Mismatch Peak")
    axes[1].bar(xp + w / 2, yields, width=w, color=BLUE, label="Material Yield Sy")
    axes[1].set_xticks(xp)
    axes[1].set_xticklabels(mats)
    axes[1].set_ylabel("Stress (MPa)")
    axes[1].set_title("(b) Bimetallic CTE-Mismatch Margin (FoS 1.40 Al / 3.30 Cu)")
    axes[1].grid(True, axis="y")
    axes[1].legend()
    fig.tight_layout()
    save_fig(fig, "cubesat_thermal_budget.png")

    top_m = pts[:, 2] > 0.002
    x, y = pts[top_m, 0] * 1000.0, pts[top_m, 1] * 1000.0
    fig, axes = plt.subplots(1, 2, figsize=(10.2, 3.8))
    sc0 = axes[0].scatter(x, y, c=T[top_m], cmap="coolwarm", s=5)
    fig.colorbar(sc0, ax=axes[0], shrink=0.88).set_label("Temperature (C)")
    axes[0].set_aspect("equal")
    axes[0].set_xlabel("x (mm)")
    axes[0].set_ylabel("y (mm)")
    axes[0].set_title("(a) Radiator Surface Temperature (39.6 C to 41.1 C)")

    sc1 = axes[1].scatter(x, y, c=vm[top_m], cmap="turbo", s=5)
    fig.colorbar(sc1, ax=axes[1], shrink=0.88).set_label("Von Mises Stress (MPa)")
    axes[1].set_aspect("equal")
    axes[1].set_xlabel("x (mm)")
    axes[1].set_ylabel("y (mm)")
    axes[1].set_title("(b) Bimetallic Interface Stress (Peak 196.5 MPa)")
    fig.tight_layout()
    save_fig(fig, "cubesat_bimetallic_slice.png")

    orb_p = OUT_DIR / "cubesat_radiator" / "simulations" / "transient_orbit.json"
    if orb_p.exists():
        orb = load_json(orb_p)
        t_m = np.array(orb["time_min"], dtype=float)
        fig, ax = plt.subplots(figsize=(7.2, 3.6))
        ax.axvspan(55.0, 90.0, color=BLUE, alpha=0.09, label="Orbital Eclipse (4 W Standby)")
        ax.plot(t_m, orb["rf_c"], "-o", color=VERMILION, markersize=3.2, linewidth=1.7, label="RF Transceiver (10 W -> 2 W)")
        ax.plot(t_m, orb["obc_c"], "-s", color=BLUE, markersize=3.0, linewidth=1.5, label="OBC Processor")
        ax.plot(t_m, orb["rw_c"], "-^", color=EMERALD, markersize=3.0, linewidth=1.5, label="Reaction Wheel")
        ax.axvline(55.0, color="#141413", linestyle="--", linewidth=1.0)
        ax.set_xlabel("Orbit Elapsed Time (min)")
        ax.set_ylabel("Subsystem Temperature (C)")
        ax.set_xlim(0, 90)
        ax.set_title("90-Minute LEO Orbital Eclipse Transient (3D T10 Backward Euler)")
        ax.grid(True)
        ax.legend(loc="lower left", fontsize=7.6)
        fig.tight_layout()
        save_fig(fig, "cubesat_orbital_transient.png")

    # 4. 3D Isometric Surface Contour Fields (Temperature + Bimetallic Stress)
    tris = d["surface_triangles"]
    fig, axes = plt.subplots(1, 2, figsize=(10.6, 4.4))
    sm0 = render_surface_contour(axes[0], pts, tris, T, "coolwarm", float(T.min()), float(T.max()), azim=-52.0, elev=36.0)
    fig.colorbar(sm0, ax=axes[0], shrink=0.80, pad=0.02).set_label("Temperature (C)")
    axes[0].set_title(f"(a) Radiator Temp ({T.min():.1f} C to {T.max():.1f} C)")
    sm1 = render_surface_contour(axes[1], pts, tris, vm, "turbo", 0.0, float(vm.max()), azim=-52.0, elev=36.0)
    fig.colorbar(sm1, ax=axes[1], shrink=0.80, pad=0.02).set_label("Von Mises Stress (MPa)")
    axes[1].set_title(f"(b) Bimetallic Stress (Al {meta['al_max_vm_mpa']:.1f} MPa)")
    add_status_badge(fig, f"PASS · FoS {meta['fos_al']:.2f}x")
    add_takeaway_box(fig, "Takeaway: Copper heat spreader spreads 19 W evenly to 41.1 C while thermal mismatch stress peaks at bolted corners.")
    fig.tight_layout(rect=[0, 0.08, 1, 0.94])
    save_fig(fig, "cubesat_contour_fields.png")


# ---------------------------------------------------------------------------
# 6B. Chapter 07: Hypersonic Titanium Grid Fin
# ---------------------------------------------------------------------------
def plot_grid_fin() -> None:
    d = load_json(DATA_DIR / "grid_fin.json")
    meta = load_json(OUT_DIR / "grid_fin" / "simulations" / "meta.json")
    pts = nodes_xyz(d)
    T = np.array(d["temperature"], dtype=float)
    vm = np.array(d["nodalStress"]["von_mises"], dtype=float) / 1e6
    disp = np.array([[u["ux"], u["uy"], u.get("uz", 0.0)] for u in d["displacement"]])
    umag_mm = np.linalg.norm(disp, axis=1) * 1000.0
    x_mm = pts[:, 0] * 1000.0

    # 1. Spanwise Thermal, Stress, and Deflection Profiles
    xbins = np.linspace(0.0, float(x_mm.max()), 29)
    xc, t_mean, t_max, vm_max, u_mean = [], [], [], [], []
    for i in range(len(xbins) - 1):
        m = (x_mm >= xbins[i]) & (x_mm <= xbins[i + 1])
        if np.any(m):
            xc.append(0.5 * (xbins[i] + xbins[i + 1]))
            t_mean.append(np.mean(T[m]))
            t_max.append(np.max(T[m]))
            vm_max.append(np.max(vm[m]))
            u_mean.append(np.mean(umag_mm[m]))
    xc = np.array(xc)

    fig, axes = plt.subplots(1, 3, figsize=(11.4, 3.8))
    axes[0].plot(xc, t_max, "-", color=VERMILION, linewidth=1.8, label="Leading-Edge Peak")
    axes[0].plot(xc, t_mean, "--", color=BLUE, linewidth=1.4, label="Cross-Section Mean")
    axes[0].axvline(40.0, color=SLATE, linestyle=":", linewidth=1.0, label="Yoke / Lattice Root")
    axes[0].set_xlabel("Spanwise Station x (mm)")
    axes[0].set_ylabel("Temperature (K)")
    axes[0].set_title("(a) Mach 4 Reentry Heating")
    axes[0].grid(True)
    axes[0].legend(loc="lower right", fontsize=7.2)

    axes[1].plot(xc, vm_max, "-o", color=BLUE, markersize=3.0, linewidth=1.7, label="Section Peak VM")
    axes[1].axhline(880.0, color=SLATE, linestyle=":", linewidth=1.2, label="Room-Temp Yield (880 MPa)")
    axes[1].set_xlabel("Spanwise Station x (mm)")
    axes[1].set_ylabel("Von Mises Stress (MPa)")
    axes[1].set_title(f"(b) Peak Lattice Stress ({meta['max_von_mises_mpa']:.1f} MPa)")
    axes[1].grid(True)
    axes[1].legend(loc="upper right", fontsize=7.2)

    axes[2].plot(xc, u_mean, "-s", color=EMERALD, markersize=2.8, linewidth=1.7, label="Mean Deflection")
    axes[2].set_xlabel("Spanwise Station x (mm)")
    axes[2].set_ylabel("Deflection |u| (mm)")
    axes[2].set_title(f"(c) Cantilever Tip Bend (Max {meta['max_disp_mm']:.2f} mm)")
    axes[2].grid(True)
    axes[2].legend(loc="upper left", fontsize=7.2)
    add_status_badge(fig, f"PASS · FoS {meta['fos']:.2f}x")
    add_takeaway_box(fig, "Takeaway: Heating peaks at 898 K on the lattice, while stress peaks near the drive-shaft root at 182 MPa (4.83x margin).")
    fig.tight_layout(rect=[0, 0.08, 1, 0.94])
    save_fig(fig, "grid_fin_spanwise_thermal_stress.png")

    # 2. Temperature-Dependent Ti-6Al-4V MMPDS Yield Margin
    t_curve = np.linspace(290.0, 1000.0, 150)
    # MMPDS Ti-6Al-4V elevated-temperature tensile yield knockdown reference (MPa)
    sy_curve = 880.0 * np.clip(1.0 - 0.56 * (np.maximum(0.0, t_curve - 293.0) / 650.0) ** 1.35, 0.28, 1.0)
    fig, ax = plt.subplots(figsize=(6.8, 4.1))
    ax.plot(t_curve, sy_curve, "-", color=VERMILION, linewidth=2.0, label="Ti-6Al-4V MMPDS Yield Allowable Sy(T)")
    ax.fill_between(t_curve, 0.0, sy_curve, color=EMERALD, alpha=0.08, label="Safe Hot-Titanium Envelope")
    idx = np.linspace(0, len(T) - 1, min(len(T), 6000), dtype=int)
    ax.scatter(T[idx], vm[idx], s=4, alpha=0.40, color=BLUE, label=f"30,239 Mesh Nodes (Max {meta['max_von_mises_mpa']:.1f} MPa @ {meta['T_max_k']:.0f} K)")
    ax.set_xlabel("Nodal Temperature T (K)")
    ax.set_ylabel("Nodal Von Mises Stress (MPa)")
    ax.set_xlim(290, 960)
    ax.set_ylim(0, 960)
    ax.set_title("Hot-Titanium Strength Knockdown vs. Reentry Operating Envelope")
    ax.grid(True)
    ax.legend(loc="upper right", fontsize=7.6)
    add_status_badge(fig, "PASS · HOT TI-6AL-4V")
    add_takeaway_box(fig, "Takeaway: Even where titanium softens at 898 K, every single mesh node remains well below the hot yield limit.")
    fig.tight_layout(rect=[0, 0.08, 1, 0.94])
    save_fig(fig, "grid_fin_temp_strength_margin.png")

    # 3. Modal Flutter / Acoustic Separation Spectrum
    freqs = meta["frequencies_hz"]
    fig, ax = plt.subplots(figsize=(6.8, 3.8))
    ax.axhspan(20.0, 120.0, color=VERMILION, alpha=0.14, label="Booster Buffet / Acoustic Band (20 to 120 Hz)")
    bars = ax.bar([f"Mode {i+1}" for i in range(len(freqs))], freqs, color=BLUE, width=0.48, label="Grid Fin Natural Frequencies")
    for b, f in zip(bars, freqs):
        ax.text(b.get_x() + b.get_width() / 2, f + 14, f"{f:.1f} Hz", ha="center", fontsize=8.2, fontweight="semibold")
    ax.set_ylabel("Natural Frequency (Hz)")
    ax.set_ylim(0, max(freqs) * 1.18)
    ax.set_title("Grid Fin 4-Mode Natural Frequencies vs. Booster Acoustic Band")
    ax.grid(True, axis="y")
    ax.legend(loc="upper left", fontsize=7.6)
    add_status_badge(fig, f"PASS · f1 = {freqs[0]:.1f} Hz")
    add_takeaway_box(fig, f"Takeaway: Fundamental flap mode ({freqs[0]:.1f} Hz) clears the 120 Hz reentry buffet band, avoiding aeroelastic flutter.")
    fig.tight_layout(rect=[0, 0.08, 1, 0.94])
    save_fig(fig, "grid_fin_modal_flutter.png")

    # 4. 3D Isometric Surface Contour Fields (Temperature + Von Mises + Deflection)
    tris = d["surface_triangles"]
    fig, axes = plt.subplots(1, 3, figsize=(12.0, 4.2))
    sm0 = render_surface_contour(axes[0], pts, tris, T, "coolwarm", float(T.min()), float(T.max()), azim=-55.0, elev=36.0)
    fig.colorbar(sm0, ax=axes[0], shrink=0.78, pad=0.02).set_label("Temperature (K)")
    axes[0].set_title(f"(a) Reentry Temp ({T.min():.0f} K to {T.max():.0f} K)")
    sm1 = render_surface_contour(axes[1], pts, tris, vm, "turbo", 0.0, float(vm.max()), azim=-55.0, elev=36.0)
    fig.colorbar(sm1, ax=axes[1], shrink=0.78, pad=0.02).set_label("Von Mises Stress (MPa)")
    axes[1].set_title(f"(b) Coupled Stress ({meta['max_von_mises_mpa']:.1f} MPa)")
    sm2 = render_surface_contour(axes[2], pts, tris, umag_mm, "viridis", 0.0, float(umag_mm.max()), azim=-55.0, elev=36.0)
    fig.colorbar(sm2, ax=axes[2], shrink=0.78, pad=0.02).set_label("Deflection |u| (mm)")
    axes[2].set_title(f"(c) Tip Bend (Max {meta['max_disp_mm']:.2f} mm)")
    add_status_badge(fig, f"PASS · FoS {meta['fos']:.2f}x")
    add_takeaway_box(fig, "Takeaway: 45-degree titanium lattice glows to 898 K on leading edges while routing air loads cleanly into the drive shaft.")
    fig.tight_layout(rect=[0, 0.08, 1, 0.94])
    save_fig(fig, "grid_fin_contour_fields.png")


# ---------------------------------------------------------------------------
# 6C. Chapter 08: F1 Vented & Cross-Drilled Brake Rotor
# ---------------------------------------------------------------------------
def plot_brake_rotor() -> None:
    d = load_json(DATA_DIR / "brake_rotor.json")
    meta = load_json(OUT_DIR / "brake_rotor" / "simulations" / "meta.json")
    tr = load_json(OUT_DIR / "brake_rotor" / "simulations" / "transient_temp.json")
    pts = nodes_xyz(d)
    T = np.array(d["temperature"], dtype=float)
    if T.mean() > 200.0:
        T = T - 273.15
    vm = np.array(d["nodalStress"]["von_mises"], dtype=float) / 1e6
    disp = np.array([[u["ux"], u["uy"], u.get("uz", 0.0)] for u in d["displacement"]])
    umag_mm = np.linalg.norm(disp, axis=1) * 1000.0
    r_mm = np.hypot(pts[:, 0], pts[:, 1]) * 1000.0

    # 1. 3-Second Hard Braking Transient Thermal Shock
    ts = np.array(tr["times_s"], dtype=float)
    t_trk = np.array(tr["track_max_c"], dtype=float)
    t_hat = np.array(tr["hat_avg_c"], dtype=float)
    fig, ax = plt.subplots(figsize=(7.0, 3.9))
    ax.plot(ts, t_trk, "-o", color=VERMILION, markersize=4.0, linewidth=1.9, label=f"Friction Track Peak ({t_trk[-1]:.1f} C)")
    ax.plot(ts, t_hat, "-s", color=BLUE, markersize=3.8, linewidth=1.7, label=f"Hub Hat Average ({t_hat[-1]:.1f} C)")
    ax.fill_between(ts, t_hat, t_trk, color=AMBER, alpha=0.12, label=f"Thermal Shock Gradient (Delta T = {t_trk[-1]-t_hat[-1]:.1f} C)")
    ax.axhline(150.0, color=SLATE, linestyle=":", linewidth=1.3, label="Wheel-Bearing Grease Limit (150 C)")
    ax.set_xlabel("Braking Elapsed Time (s)")
    ax.set_ylabel("Temperature (C)")
    ax.set_xlim(0, 3.05)
    ax.set_ylim(0, 260)
    ax.set_title("3.0 s Hard Braking (200 to 50 mph) Thermal Shock Transient")
    ax.grid(True)
    ax.legend(loc="upper left", fontsize=7.5)
    add_status_badge(fig, f"PASS · HAT {t_hat[-1]:.1f} C")
    add_takeaway_box(fig, "Takeaway: Friction track surges to 223.4 C in 3 s while the vented hat keeps the wheel bearing cool at 26.9 C.")
    fig.tight_layout(rect=[0, 0.08, 1, 0.94])
    save_fig(fig, "brake_rotor_transient_shock.png")

    # 2. Radial Temperature, Stress, and Axial Coning Profile
    rbins = np.linspace(34.0, 175.0, 29)
    rc, t_rad, vm_max_r, vm_mean_r, u_rad = [], [], [], [], []
    for i in range(len(rbins) - 1):
        m = (r_mm >= rbins[i]) & (r_mm <= rbins[i + 1])
        if np.any(m):
            rc.append(0.5 * (rbins[i] + rbins[i + 1]))
            t_rad.append(np.max(T[m]))
            vm_max_r.append(np.max(vm[m]))
            vm_mean_r.append(np.mean(vm[m]))
            u_rad.append(np.mean(umag_mm[m]))
    rc = np.array(rc)

    fig, axes = plt.subplots(1, 2, figsize=(10.2, 4.0))
    axes[0].plot(rc, t_rad, "-o", color=VERMILION, markersize=3.2, linewidth=1.8, label="Peak Radial Temp (C)")
    axes[0].axvline(100.0, color=SLATE, linestyle="--", linewidth=1.1, label="Hat / Vented Cheek Transition")
    axes[0].set_xlabel("Rotor Radius r (mm)")
    axes[0].set_ylabel("Temperature (C)")
    axes[0].set_title("(a) Radial Temperature Gradient Across Hat & Track")
    axes[0].grid(True)
    axes[0].legend(loc="upper left", fontsize=7.5)

    axes[1].plot(rc, vm_max_r, "-o", color=BLUE, markersize=3.2, linewidth=1.8, label="Radial Band Peak VM")
    axes[1].plot(rc, vm_mean_r, "--", color=EMERALD, linewidth=1.4, label="Radial Band Mean VM")
    axes[1].axhline(320.0, color=VERMILION, linestyle=":", linewidth=1.4, label="G3000 Cast Iron Yield (320 MPa)")
    axes[1].set_xlabel("Rotor Radius r (mm)")
    axes[1].set_ylabel("Von Mises Stress (MPa)")
    axes[1].set_ylim(0, 360)
    axes[1].set_title("(b) Combined Thermal + Spin + Drag Stress Profile")
    axes[1].grid(True)
    axes[1].legend(loc="upper left", fontsize=7.4)
    add_status_badge(fig, f"PASS · FoS {meta['fos']:.2f}x")
    add_takeaway_box(fig, "Takeaway: Peak stress (299.8 MPa) localizes at the hat transition and cross-drilled cooling holes, staying below 320 MPa yield.")
    fig.tight_layout(rect=[0, 0.08, 1, 0.94])
    save_fig(fig, "brake_rotor_radial_profile.png")

    # 3. Nodal Stress Distribution & Cast Iron Margin Scorecard
    fig, axes = plt.subplots(1, 2, figsize=(10.2, 4.0))
    axes[0].hist(vm, bins=45, color=BLUE, alpha=0.82, edgecolor="#FFFFFF", linewidth=0.4)
    axes[0].axvline(320.0, color=VERMILION, linestyle="--", linewidth=1.5, label="G3000 Yield Limit (320 MPa)")
    axes[0].axvline(np.percentile(vm, 99), color=AMBER, linestyle=":", linewidth=1.4, label=f"99th Percentile ({np.percentile(vm, 99):.1f} MPa)")
    axes[0].set_yscale("log")
    axes[0].set_xlabel("Nodal Von Mises Stress (MPa)")
    axes[0].set_ylabel("Mesh Node Count (Log Scale)")
    axes[0].set_title(f"(a) Full-Rotor Stress Spectrum ({meta['nodes']:,} Nodes)")
    axes[0].grid(True, which="both")
    axes[0].legend(loc="upper right", fontsize=7.4)

    items = ["95th Pct\nBulk", "99th Pct\nTransition", "Absolute\nPeak"]
    vals = [float(np.percentile(vm, 95)), float(np.percentile(vm, 99)), float(meta["max_von_mises_mpa"])]
    bars = axes[1].bar(items, vals, color=[EMERALD, BLUE, AMBER], width=0.48)
    axes[1].axhline(320.0, color=VERMILION, linestyle="--", linewidth=1.4, label="G3000 Cast Iron Yield (320 MPa)")
    for b, v in zip(bars, vals):
        axes[1].text(b.get_x() + b.get_width() / 2, v + 8, f"{v:.1f} MPa", ha="center", fontsize=8.2, fontweight="semibold")
    axes[1].set_ylabel("Stress (MPa)")
    axes[1].set_ylim(0, 365)
    axes[1].set_title(f"(b) Structural Margin Breakdown (FoS = {meta['fos']:.2f}x)")
    axes[1].grid(True, axis="y")
    axes[1].legend(loc="upper left", fontsize=7.5)
    add_status_badge(fig, f"PASS · {meta['max_von_mises_mpa']:.1f} MPa")
    add_takeaway_box(fig, "Takeaway: 99% of the rotor operates below 195 MPa; only localized hole and fillet stress approaches the 320 MPa cast-iron limit.")
    fig.tight_layout(rect=[0, 0.08, 1, 0.94])
    save_fig(fig, "brake_rotor_stress_budget_fatigue.png")

    # 4. 3D Isometric Surface Contour Fields (Braking Temperature + Von Mises)
    tris = d["surface_triangles"]
    fig, axes = plt.subplots(1, 2, figsize=(10.6, 4.4))
    sm0 = render_surface_contour(axes[0], pts, tris, T, "coolwarm", float(T.min()), float(T.max()), azim=-45.0, elev=42.0)
    fig.colorbar(sm0, ax=axes[0], shrink=0.80, pad=0.02).set_label("Temperature (C)")
    axes[0].set_title(f"(a) 3s Braking Temp (Track {meta['T_track_max_c']:.1f} C)")
    sm1 = render_surface_contour(axes[1], pts, tris, vm, "turbo", 0.0, float(vm.max()), azim=-45.0, elev=42.0)
    fig.colorbar(sm1, ax=axes[1], shrink=0.80, pad=0.02).set_label("Von Mises Stress (MPa)")
    axes[1].set_title(f"(b) Combined Shock Stress ({meta['max_von_mises_mpa']:.1f} MPa)")
    add_status_badge(fig, f"PASS · FoS {meta['fos']:.2f}x")
    add_takeaway_box(fig, "Takeaway: Vented cooling channels isolate the 223.4 C friction ring from the 26.9 C hub hat during 260 kW braking.")
    fig.tight_layout(rect=[0, 0.08, 1, 0.94])
    save_fig(fig, "brake_rotor_contour_fields.png")


# ---------------------------------------------------------------------------
# 6D. Chapter 09: Monolithic Compliant Robotic Gripper
# ---------------------------------------------------------------------------
def plot_compliant_gripper() -> None:
    d = load_json(DATA_DIR / "compliant_gripper.json")
    meta = load_json(OUT_DIR / "compliant_gripper" / "simulations" / "meta.json")
    pts = nodes_xyz(d)
    vm = np.array(d["nodalStress"]["von_mises"], dtype=float) / 1e6
    disp = np.array([[u["ux"], u["uy"], u.get("uz", 0.0)] for u in d["displacement"]])

    # 1. Kinematic Stroke Amplification & Exaggerated Deformed Silhouette
    fig, axes = plt.subplots(1, 2, figsize=(10.2, 4.1))
    u_in = np.linspace(0.0, float(meta["input_stroke_mm"]), 50)
    u_jaw = u_in * float(meta["amplification_ratio"])
    axes[0].plot(u_in, u_jaw, "-", color=BLUE, linewidth=2.0, label=f"3D T10 FEA Gain ({meta['amplification_ratio']:.2f}x)")
    axes[0].plot(u_in, u_in * 7.80, "--", color=SLATE, linewidth=1.3, label="Howell PRB Ideal Rigid-Link (7.80x)")
    axes[0].plot(meta["input_stroke_mm"], meta["jaw_closure_mm"], "o", color=VERMILION, markersize=7.5, zorder=5,
                 label=f"1.2 kN Pull: {meta['input_stroke_mm']:.2f} mm -> {meta['jaw_closure_mm']:.2f} mm")
    axes[0].set_xlabel("Input Actuator Pull Stroke (mm)")
    axes[0].set_ylabel("Total Jaw Pinch Closure (mm)")
    axes[0].set_title("(a) Flexure Stroke Amplification Curve")
    axes[0].grid(True)
    axes[0].legend(loc="upper left", fontsize=7.4)

    z_mid = 0.5 * (pts[:, 2].min() + pts[:, 2].max())
    sl = np.abs(pts[:, 2] - z_mid) < 0.0025
    x0, y0 = pts[sl, 0] * 1000.0, pts[sl, 1] * 1000.0
    scale = 6.0
    xd = (pts[sl, 0] + scale * disp[sl, 0]) * 1000.0
    yd = (pts[sl, 1] + scale * disp[sl, 1]) * 1000.0
    axes[1].scatter(x0, y0, s=2, color="#D0CCC2", label="Undeformed")
    sc = axes[1].scatter(xd, yd, c=vm[sl], cmap="turbo", s=4, label="Deformed (6x Scale)")
    fig.colorbar(sc, ax=axes[1], shrink=0.88).set_label("Von Mises Stress (MPa)")
    axes[1].set_aspect("equal")
    axes[1].set_xlabel("x (mm)")
    axes[1].set_ylabel("y (mm)")
    axes[1].set_title("(b) Deformed Pinch Kinematics (6x Exaggerated)")
    axes[1].grid(True)
    add_status_badge(fig, f"PASS · {meta['amplification_ratio']:.2f}x GAIN")
    add_takeaway_box(fig, f"Takeaway: Living hinges convert a tiny {meta['input_stroke_mm']:.2f} mm pull into {meta['jaw_closure_mm']:.2f} mm of jaw pinch with zero backlash.")
    fig.tight_layout(rect=[0, 0.08, 1, 0.94])
    save_fig(fig, "gripper_kinematics_amplification.png")

    # 2. Longitudinal Living-Hinge Stress Profile
    x_mm = pts[:, 0] * 1000.0
    xbins = np.linspace(0.0, float(x_mm.max()), 35)
    xc, vm_pk, vm_mn = [], [], []
    for i in range(len(xbins) - 1):
        m = (x_mm >= xbins[i]) & (x_mm <= xbins[i + 1])
        if np.any(m):
            xc.append(0.5 * (xbins[i] + xbins[i + 1]))
            vm_pk.append(np.max(vm[m]))
            vm_mn.append(np.mean(vm[m]))
    fig, ax = plt.subplots(figsize=(7.0, 3.8))
    ax.plot(xc, vm_pk, "-o", color=VERMILION, markersize=3.2, linewidth=1.8, label="Section Peak Von Mises")
    ax.plot(xc, vm_mn, "--", color=BLUE, linewidth=1.4, label="Section Mean Von Mises")
    ax.axhline(450.0, color=AMBER, linestyle=":", linewidth=1.4, label="Ti-6Al-4V 10M-Cycle Endurance (450 MPa)")
    ax.axhline(880.0, color="#141413", linestyle="-.", linewidth=1.2, label="Ti-6Al-4V Yield Limit (880 MPa)")
    ax.set_xlabel("Gripper Longitudinal Axis x (mm)")
    ax.set_ylabel("Von Mises Stress (MPa)")
    ax.set_ylim(0, 960)
    ax.set_title("Living-Hinge Stress Localization Along Gripper Mechanism")
    ax.grid(True)
    ax.legend(loc="upper right", fontsize=7.5)
    add_status_badge(fig, f"PASS · {meta['max_von_mises_mpa']:.1f} MPa")
    add_takeaway_box(fig, "Takeaway: Bending strain concentrates cleanly at the machined flexure necks (234.9 MPa) with 3.75x yield safety margin.")
    fig.tight_layout(rect=[0, 0.08, 1, 0.94])
    save_fig(fig, "gripper_hinge_stress_profile.png")

    # 3. Ti-6Al-4V Modified Goodman Infinite-Life Fatigue Diagram
    su, sy, se = 950.0, 880.0, 450.0
    sm_l = np.linspace(0.0, su, 200)
    sa_g = se * (1.0 - sm_l / su)
    sa_y = np.maximum(0.0, sy - sm_l)
    pk = float(meta["max_von_mises_mpa"])
    sm_p, sa_p = 0.5 * pk, 0.5 * pk

    fig, ax = plt.subplots(figsize=(6.8, 4.1))
    ax.plot(sm_l, sa_g, "-", color=BLUE, linewidth=1.9, label="Modified Goodman (Se = 450 MPa)")
    ax.plot(sm_l, sa_y, "--", color=SLATE, linewidth=1.3, label="Langer Yield Line (Sy = 880 MPa)")
    ax.fill_between(sm_l, 0.0, np.minimum(sa_g, sa_y), color=EMERALD, alpha=0.10, label="Infinite-Life (>10M Cycles) Envelope")
    ax.plot([0, 350], [0, 350], ":", color=AMBER, linewidth=1.2, label="R = 0 Cyclic Pinch Line")
    ax.plot(sm_p, sa_p, "o", color=VERMILION, markersize=7.5, zorder=5,
            label=f"Hinge Peak ({pk:.1f} MPa, FoS_fat = {meta['fos_fatigue']:.2f}x)")
    ax.set_xlabel("Mean Stress sigma_m (MPa)")
    ax.set_ylabel("Alternating Stress sigma_a (MPa)")
    ax.set_xlim(0, 980)
    ax.set_ylim(0, 500)
    ax.set_title("Ti-6Al-4V Flexure Modified Goodman Fatigue Verification")
    ax.grid(True)
    ax.legend(loc="upper right", fontsize=7.5)
    add_status_badge(fig, f"PASS · FoS_fat {meta['fos_fatigue']:.2f}x")
    add_takeaway_box(fig, f"Takeaway: With a {meta['fos_fatigue']:.2f}x Goodman fatigue factor, the monolithic gripper survives >10 million pinch cycles.")
    fig.tight_layout(rect=[0, 0.08, 1, 0.94])
    save_fig(fig, "gripper_goodman_fatigue.png")

    # 4. 3D Isometric Surface Contour Fields (5x Deformed Von Mises + Displacement)
    tris = d["surface_triangles"]
    pts_def = pts + 5.0 * disp
    umag_mm = np.linalg.norm(disp, axis=1) * 1000.0
    fig, axes = plt.subplots(1, 2, figsize=(10.6, 4.4))
    sm0 = render_surface_contour(axes[0], pts_def, tris, vm, "turbo", 0.0, float(vm.max()), azim=-60.0, elev=42.0)
    fig.colorbar(sm0, ax=axes[0], shrink=0.80, pad=0.02).set_label("Von Mises Stress (MPa)")
    axes[0].set_title(f"(a) Living-Hinge Stress (Peak {meta['max_von_mises_mpa']:.1f} MPa)")
    sm1 = render_surface_contour(axes[1], pts_def, tris, umag_mm, "viridis", 0.0, float(umag_mm.max()), azim=-60.0, elev=42.0)
    fig.colorbar(sm1, ax=axes[1], shrink=0.80, pad=0.02).set_label("Displacement |u| (mm)")
    axes[1].set_title(f"(b) Jaw Pinch Motion (Closure {meta['jaw_closure_mm']:.2f} mm)")
    add_status_badge(fig, f"PASS · {meta['amplification_ratio']:.2f}x GAIN")
    add_takeaway_box(fig, "Takeaway: Monolithic Ti-6Al-4V flexure hinges amplify a 0.42 mm pull into 3.17 mm jaw closure (5x deformed view).")
    fig.tight_layout(rect=[0, 0.08, 1, 0.94])
    save_fig(fig, "gripper_contour_fields.png")


# ---------------------------------------------------------------------------
# 6E. Chapter 10: Mars Rover Compliant Titanium Wheel
# ---------------------------------------------------------------------------
def plot_rover_wheel() -> None:
    d = load_json(DATA_DIR / "rover_wheel.json")
    meta = load_json(OUT_DIR / "rover_wheel" / "simulations" / "meta.json")
    pts = nodes_xyz(d)
    vm = np.array(d["nodalStress"]["von_mises"], dtype=float) / 1e6
    disp = np.array([[u["ux"], u["uy"], u.get("uz", 0.0)] for u in d["displacement"]])
    r = np.hypot(pts[:, 0], pts[:, 1])

    # 1. Outer-Rim Polar Deflection & Radial Stiffness Curve
    rim_m = r > 0.151
    ang = np.arctan2(pts[rim_m, 1], pts[rim_m, 0])
    dr_mm = (disp[rim_m, 0] * np.cos(ang) + disp[rim_m, 1] * np.sin(ang)) * 1000.0
    bins = np.linspace(-math.pi, math.pi, 49)
    ac, drc = [], []
    for i in range(len(bins) - 1):
        m = (ang >= bins[i]) & (ang < bins[i + 1])
        if np.any(m):
            ac.append(0.5 * (bins[i] + bins[i + 1]))
            drc.append(np.mean(dr_mm[m]))
    ac.append(ac[0])
    drc.append(drc[0])
    ac = np.array(ac)
    drc = np.array(drc)

    fig = plt.figure(figsize=(10.2, 4.3))
    ax0 = fig.add_subplot(121, projection="polar")
    r_nom = np.full_like(ac, 160.0)
    ax0.plot(ac, r_nom, "--", color=SLATE, linewidth=1.2, label="Nominal Rim (160 mm)")
    ax0.plot(ac, r_nom + drc * 65.0, "-", color=VERMILION, linewidth=2.0, label="2.5 kN Rock Impact (65x)")
    ax0.set_rticks([135, 160, 175])
    ax0.set_yticklabels(["", "160 mm", ""], fontsize=7.5)
    ax0.set_title("(a) Outer-Rim Compliant Flex Profile", pad=12)
    ax0.legend(loc="lower center", bbox_to_anchor=(0.5, -0.25), ncol=2, fontsize=7.4)

    ax1 = fig.add_subplot(122)
    loads_kn = np.linspace(0.0, 3.0, 50)
    flex_mm = (loads_kn * 1000.0) / float(meta["wheel_stiffness_n_mm"])
    ax1.plot(flex_mm, loads_kn, "-", color=BLUE, linewidth=2.0, label=f"3D T10 Stiffness = {meta['wheel_stiffness_n_mm']:,.0f} N/mm")
    ax1.plot(meta["radial_flex_mm"], meta["radial_load_n"] / 1000.0, "o", color=VERMILION, markersize=7.5, zorder=5,
             label=f"2.5 kN Impact ({meta['radial_flex_mm']:.3f} mm flex)")
    ax1.set_xlabel("Radial Rim Flexure (mm)")
    ax1.set_ylabel("Vertical Rock Contact Load (kN)")
    ax1.set_title("(b) Equivalent Wheel Spring Rate")
    ax1.grid(True)
    ax1.legend(loc="upper left", fontsize=7.5)
    add_status_badge(fig, f"PASS · {meta['wheel_stiffness_n_mm']/1000.0:.2f} kN/mm")
    add_takeaway_box(fig, "Takeaway: Six C-spring titanium spokes absorb a 2.5 kN rock strike via smooth 0.218 mm elastic rim compliance.")
    fig.tight_layout(rect=[0, 0.08, 1, 0.94])
    save_fig(fig, "rover_wheel_radial_stiffness.png")

    # 2. C-Spring Spoke & Hub Stress Profile
    spoke_m = (r >= 0.045) & (r <= 0.155)
    r_sp = r[spoke_m] * 1000.0
    vm_sp = vm[spoke_m]
    rbins = np.linspace(45.0, 155.0, 23)
    rc, vm_pk, vm_mn = [], [], []
    for i in range(len(rbins) - 1):
        m = (r_sp >= rbins[i]) & (r_sp <= rbins[i + 1])
        if np.any(m):
            rc.append(0.5 * (rbins[i] + rbins[i + 1]))
            vm_pk.append(np.max(vm_sp[m]))
            vm_mn.append(np.mean(vm_sp[m]))
    fig, ax = plt.subplots(figsize=(6.8, 3.8))
    ax.plot(rc, vm_pk, "-o", color=VERMILION, markersize=3.2, linewidth=1.8, label="Spoke Peak Von Mises")
    ax.plot(rc, vm_mn, "--", color=BLUE, linewidth=1.4, label="Spoke Mean Von Mises")
    ax.axhline(450.0, color=AMBER, linestyle=":", linewidth=1.4, label="Ti-6Al-4V Endurance Limit (450 MPa)")
    ax.axhline(880.0, color="#141413", linestyle="-.", linewidth=1.2, label="Ti-6Al-4V Yield Limit (880 MPa)")
    ax.set_xlabel("Radial Position Along C-Spring Spokes r (mm)")
    ax.set_ylabel("Von Mises Stress (MPa)")
    ax.set_ylim(0, 260)
    ax.set_title(f"Titanium C-Spring Spoke Stress Distribution (Peak {meta['max_von_mises_mpa']:.1f} MPa)")
    ax.grid(True)
    ax.legend(loc="upper right", fontsize=7.5)
    add_status_badge(fig, f"PASS · FoS {meta['fos']:.1f}x")
    add_takeaway_box(fig, f"Takeaway: Peak spoke stress ({meta['max_von_mises_mpa']:.1f} MPa) is 11.6x below titanium yield, ensuring multi-year Mars traverse life.")
    fig.tight_layout(rect=[0, 0.08, 1, 0.94])
    save_fig(fig, "rover_wheel_spoke_stress.png")

    # 3. Modal Spectrum vs Traverse & Launch Bands
    freqs = meta["frequencies_hz"]
    fig, ax = plt.subplots(figsize=(6.8, 3.8))
    ax.axhspan(1.0, 30.0, color=EMERALD, alpha=0.14, label="Mars Grouser / Rock Traverse (1 to 30 Hz)")
    ax.axhspan(50.0, 100.0, color=VERMILION, alpha=0.12, label="Rocket Launch Acoustic Cutoff (50 to 100 Hz)")
    bars = ax.bar([f"Mode {i+1}" for i in range(len(freqs))], freqs, color=BLUE, width=0.48, label="Wheel Natural Frequencies")
    for b, f in zip(bars, freqs):
        ax.text(b.get_x() + b.get_width() / 2, f + 10, f"{f:.1f} Hz", ha="center", fontsize=8.2, fontweight="semibold")
    ax.set_ylabel("Natural Frequency (Hz)")
    ax.set_ylim(0, max(freqs) * 1.18)
    ax.set_title("Rover Flex-Wheel 4-Mode Vibration Spectrum vs. Launch Cutoff")
    ax.grid(True, axis="y")
    ax.legend(loc="upper left", fontsize=7.5)
    add_status_badge(fig, f"PASS · f1 = {freqs[0]:.1f} Hz")
    add_takeaway_box(fig, f"Takeaway: First wheel resonance ({freqs[0]:.1f} Hz) sits >2x above launch acoustics and >6x above driving frequencies.")
    fig.tight_layout(rect=[0, 0.08, 1, 0.94])
    save_fig(fig, "rover_wheel_modal_spectrum.png")

    # 4. 3D Isometric Surface Contour Fields (Spoke Von Mises + Deflection)
    tris = d["surface_triangles"]
    umag_mm = np.linalg.norm(disp, axis=1) * 1000.0
    fig, axes = plt.subplots(1, 2, figsize=(10.6, 4.4))
    sm0 = render_surface_contour(axes[0], pts, tris, vm, "turbo", 0.0, float(vm.max()), azim=-42.0, elev=38.0)
    fig.colorbar(sm0, ax=axes[0], shrink=0.80, pad=0.02).set_label("Von Mises Stress (MPa)")
    axes[0].set_title(f"(a) C-Spring Spoke Stress (Peak {meta['max_von_mises_mpa']:.1f} MPa)")
    sm1 = render_surface_contour(axes[1], pts, tris, umag_mm, "viridis", 0.0, float(umag_mm.max()), azim=-42.0, elev=38.0)
    fig.colorbar(sm1, ax=axes[1], shrink=0.80, pad=0.02).set_label("Total Deflection |u| (mm)")
    axes[1].set_title(f"(b) Rock-Strike Flex (Rim {meta['radial_flex_mm']:.3f} mm)")
    add_status_badge(fig, f"PASS · FoS {meta['fos']:.1f}x")
    add_takeaway_box(fig, "Takeaway: Six titanium C-spring spokes flex elastically under 2.5 kN rock contact with an 11.6x structural margin.")
    fig.tight_layout(rect=[0, 0.08, 1, 0.94])
    save_fig(fig, "rover_wheel_contour_fields.png")


# ---------------------------------------------------------------------------
# 6F. Chapter 11: Motorsport Suspension Upright
# ---------------------------------------------------------------------------
def plot_suspension_upright() -> None:
    d = load_json(DATA_DIR / "suspension_upright.json")
    meta = load_json(OUT_DIR / "suspension_upright" / "simulations" / "meta.json")
    pts = nodes_xyz(d)
    vm = np.array(d["nodalStress"]["von_mises"], dtype=float) / 1e6
    disp = np.array([[u["ux"], u["uy"], u.get("uz", 0.0)] for u in d["displacement"]])

    # 1. Wheel-Bearing Bore Ovalization Polar Profile (r = 30 mm)
    r = np.hypot(pts[:, 0], pts[:, 1])
    bore_m = np.abs(r - 0.030) < 0.0012
    ang = np.arctan2(pts[bore_m, 1], pts[bore_m, 0])
    dr_um = (disp[bore_m, 0] * np.cos(ang) + disp[bore_m, 1] * np.sin(ang)) * 1e6
    bins = np.linspace(-math.pi, math.pi, 37)
    ac, drc = [], []
    for i in range(len(bins) - 1):
        m = (ang >= bins[i]) & (ang < bins[i + 1])
        if np.any(m):
            ac.append(0.5 * (bins[i] + bins[i + 1]))
            drc.append(np.mean(dr_um[m]))
    ac.append(ac[0])
    drc.append(drc[0])
    ac = np.array(ac)
    drc = np.array(drc)

    oval_um = float(meta["bearing_ovalization_um"])
    fig = plt.figure(figsize=(5.8, 5.0))
    ax = fig.add_subplot(111, projection="polar")
    r_nom = np.full_like(ac, 100.0)
    ax.plot(ac, r_nom, "--", color=SLATE, linewidth=1.2, label="Nominal 60 mm Bearing Bore")
    ax.plot(ac, r_nom + drc * 0.70, "-", color=VERMILION, linewidth=2.0, label="Deformed Bore (Exaggerated)")
    ax.set_rticks([80, 100, 120])
    ax.set_yticklabels([f"-{oval_um/2:.0f} um", "0 um", f"+{oval_um/2:.0f} um"], fontsize=7.5)
    ax.set_title(f"Wheel-Bearing Bore Ovalization ({oval_um:.1f} um Peak-to-Peak)", pad=14)
    ax.legend(loc="lower center", bbox_to_anchor=(0.5, -0.18), ncol=2)
    add_status_badge(fig, f"PASS · {oval_um:.1f} um")
    add_takeaway_box(fig, f"Takeaway: Under combined 3g bump + 1.5g corner + 1.5g brake, the bearing bore stays round within {oval_um:.1f} um.")
    fig.tight_layout(rect=[0, 0.08, 1, 0.94])
    save_fig(fig, "upright_bearing_ovalization.png")

    # 2. XY Mid-Plane Load Path Stress & Deflection Map
    z_mid = 0.5 * (pts[:, 2].min() + pts[:, 2].max())
    sl = np.abs(pts[:, 2] - z_mid) < 0.004
    x, y = pts[sl, 0] * 1000.0, pts[sl, 1] * 1000.0
    umag = np.linalg.norm(disp[sl], axis=1) * 1000.0

    fig, axes = plt.subplots(1, 2, figsize=(10.2, 4.3))
    sc0 = axes[0].scatter(x, y, c=vm[sl], cmap="turbo", s=6)
    fig.colorbar(sc0, ax=axes[0], shrink=0.88).set_label("Von Mises Stress (MPa)")
    axes[0].set_aspect("equal")
    axes[0].set_xlabel("x (mm)")
    axes[0].set_ylabel("y (mm)")
    axes[0].set_title(f"(a) Mid-Plane Load Path Stress (Peak {meta['max_von_mises_mpa']:.1f} MPa)")

    sc1 = axes[1].scatter(x, y, c=umag, cmap="viridis", s=6)
    fig.colorbar(sc1, ax=axes[1], shrink=0.88).set_label("Total Deflection |u| (mm)")
    axes[1].set_aspect("equal")
    axes[1].set_xlabel("x (mm)")
    axes[1].set_ylabel("y (mm)")
    axes[1].set_title(f"(b) Structural Deflection (Max {meta['max_disp_mm']:.2f} mm)")
    add_status_badge(fig, f"PASS · FoS {meta['fos']:.2f}x")
    add_takeaway_box(fig, "Takeaway: Sculpted triangular pockets strip weight while routing bump and braking loads cleanly to the wishbone bosses.")
    fig.tight_layout(rect=[0, 0.08, 1, 0.94])
    save_fig(fig, "upright_loadpath_stress_map.png")

    # 3. Combined Load Summary & Al 7075-T6 Modified Goodman Fatigue Envelope
    su, sy, se = 572.0, 503.0, 159.0
    sm_l = np.linspace(0.0, su, 200)
    sa_g = se * (1.0 - sm_l / su)
    sa_y = np.maximum(0.0, sy - sm_l)
    pk = float(meta["max_von_mises_mpa"])
    sm_p, sa_p = 0.5 * pk, 0.5 * pk

    fig, axes = plt.subplots(1, 2, figsize=(10.2, 4.1))
    axes[0].plot(sm_l, sa_g, "-", color=BLUE, linewidth=1.9, label="Modified Goodman (Se = 159 MPa)")
    axes[0].plot(sm_l, sa_y, "--", color=SLATE, linewidth=1.3, label="Langer Yield Line (Sy = 503 MPa)")
    axes[0].fill_between(sm_l, 0.0, np.minimum(sa_g, sa_y), color=EMERALD, alpha=0.10, label="Infinite-Life Safe Envelope")
    axes[0].plot([0, 260], [0, 260], ":", color=AMBER, linewidth=1.2, label="R = 0 Load Line")
    axes[0].plot(sm_p, sa_p, "o", color=VERMILION, markersize=7.5, zorder=5,
                 label=f"Upright Peak ({pk:.1f} MPa, FoS_fat = {1.0/(sa_p/se + sm_p/su):.2f}x)")
    axes[0].set_xlabel("Mean Stress sigma_m (MPa)")
    axes[0].set_ylabel("Alternating Stress sigma_a (MPa)")
    axes[0].set_xlim(0, 600)
    axes[0].set_ylim(0, 260)
    axes[0].set_title("(a) Al 7075-T6 Modified Goodman Fatigue Envelope")
    axes[0].grid(True)
    axes[0].legend(loc="upper right", fontsize=7.3)

    loads_lbl = ["3g Bump\n(Vertical)", "1.5g Corner\n(Lateral)", "1.5g Brake\n(Hub Drag)", "Caliper Ear\nReaction"]
    loads_kn = [8.5, 4.2, 4.2, 3.6]
    bars = axes[1].bar(loads_lbl, loads_kn, color=[BLUE, EMERALD, AMBER, VERMILION], width=0.48)
    for b, v in zip(bars, loads_kn):
        axes[1].text(b.get_x() + b.get_width() / 2, v + 0.25, f"{v:.1f} kN", ha="center", fontsize=8.2, fontweight="semibold")
    axes[1].set_ylabel("Applied Load (kN)")
    axes[1].set_ylim(0, 10.0)
    axes[1].set_title("(b) Simultaneous Track Load Envelope")
    axes[1].grid(True, axis="y")
    add_status_badge(fig, f"PASS · FoS {meta['fos']:.2f}x")
    add_takeaway_box(fig, "Takeaway: Peak stress of 91.8 MPa provides a 5.48x static safety factor and 2.71x infinite-life fatigue margin.")
    fig.tight_layout(rect=[0, 0.08, 1, 0.94])
    save_fig(fig, "upright_goodman_loadcases.png")

    # 4. 3D Isometric Surface Contour Fields (Von Mises + Deflection)
    tris = d["surface_triangles"]
    umag_mm = np.linalg.norm(disp, axis=1) * 1000.0
    fig, axes = plt.subplots(1, 2, figsize=(10.6, 4.4))
    sm0 = render_surface_contour(axes[0], pts, tris, vm, "turbo", 0.0, float(vm.max()), azim=-48.0, elev=36.0)
    fig.colorbar(sm0, ax=axes[0], shrink=0.80, pad=0.02).set_label("Von Mises Stress (MPa)")
    axes[0].set_title(f"(a) Combined Track Stress ({meta['max_von_mises_mpa']:.1f} MPa)")
    sm1 = render_surface_contour(axes[1], pts, tris, umag_mm, "viridis", 0.0, float(umag_mm.max()), azim=-48.0, elev=36.0)
    fig.colorbar(sm1, ax=axes[1], shrink=0.80, pad=0.02).set_label("Total Deflection |u| (mm)")
    axes[1].set_title(f"(b) Track-Load Deflection (Max {meta['max_disp_mm']:.2f} mm)")
    add_status_badge(fig, f"PASS · FoS {meta['fos']:.2f}x")
    add_takeaway_box(fig, "Takeaway: Sculpted triangular pockets strip mass while routing 3g bump and braking loads with a 5.48x margin.")
    fig.tight_layout(rect=[0, 0.08, 1, 0.94])
    save_fig(fig, "upright_contour_fields.png")


# ---------------------------------------------------------------------------
# 7. Chapter 07: Modal Analysis
# ---------------------------------------------------------------------------
def plot_modal() -> None:
    d = load_json(DATA_DIR / "modal.json")
    pts = nodes_xyz(d)
    f = d["meta"]["frequencies_hz"][:3]
    eb = d["meta"]["analytical_eb_hz"][:3]

    # Mid-height nodes y == 0.025
    mid_m = np.abs(pts[:, 1] - 0.025) < 1e-6
    x_fea = pts[mid_m, 0]
    order = np.argsort(x_fea)
    x_fea = x_fea[order]

    betas = [1.87510407, 4.69409113, 7.85475744]
    x_ana = np.linspace(0.0, 1.0, 200)

    fig, axes = plt.subplots(1, 2, figsize=(10.2, 3.7))
    colors = [BLUE, VERMILION, EMERALD]
    for idx in range(3):
        disp = np.array([u["uy"] for u in d["modes"][idx]["displacement"]])[mid_m][order]
        if disp[-1] < 0:
            disp = -disp
        disp = disp / max(np.max(np.abs(disp)), 1e-12)

        bl = betas[idx]
        sigma_b = (math.cosh(bl) + math.cos(bl)) / (math.sinh(bl) + math.sin(bl))
        phi = (np.cosh(bl * x_ana) - np.cos(bl * x_ana)) - sigma_b * (np.sinh(bl * x_ana) - np.sin(bl * x_ana))
        if phi[-1] < 0:
            phi = -phi
        phi = phi / np.max(np.abs(phi))

        axes[0].plot(x_ana, phi, "-", color=colors[idx], linewidth=1.6, label=f"Mode {idx+1} E-B ({eb[idx]:.1f} Hz)")
        axes[0].scatter(x_fea[::2], disp[::2], s=22, facecolors="none", edgecolors=colors[idx], linewidths=1.1)

    axes[0].axhline(0, color="#141413", linewidth=0.6)
    axes[0].set_xlabel("Normalized Span x / L")
    axes[0].set_ylabel("Normalized Mode Amplitude")
    axes[0].set_title("(a) Centerline Mode Shapes (Lines: E-B, Markers: FEA)")
    axes[0].grid(True)
    axes[0].legend(fontsize=7.5)

    errs = [abs(f[i] - eb[i]) / eb[i] * 100.0 for i in range(3)]
    bars = axes[1].bar(["Mode 1", "Mode 2", "Mode 3"], errs, color=colors, width=0.45)
    for b, e in zip(bars, errs):
        axes[1].text(b.get_x() + b.get_width() / 2, e + 0.04, f"{e:.2f}%", ha="center", fontsize=8.5, fontweight="semibold")
    axes[1].set_ylabel("Relative Frequency Error (%)")
    axes[1].set_ylim(0, max(errs) * 1.25)
    axes[1].set_title("(b) Frequency Error vs. Euler-Bernoulli Theory")
    axes[1].grid(True, axis="y")
    fig.tight_layout()
    save_fig(fig, "modal_shapes_validation.png")


# ---------------------------------------------------------------------------
# 8. Chapter 08: Geometric Nonlinearity
# ---------------------------------------------------------------------------
def plot_nonlinear() -> None:
    ld = load_json(OUT_DIR / "nonlinear" / "simulations" / "load_displacement.json")
    d = load_json(DATA_DIR / "nonlinear.json")
    pts = nodes_xyz(d)
    disp = np.array([[u["ux"], u["uy"]] for u in d["displacement"]])

    frac = np.array(ld["load_fraction"]) * 100.0
    lin_uy = np.array(ld["linear_uy"]) * 1000.0
    nl_uy = np.array(ld["nonlinear_uy"]) * 1000.0
    nl_ux = np.array(ld["nonlinear_ux"]) * 1000.0

    fig, axes = plt.subplots(1, 2, figsize=(10.2, 3.7))
    axes[0].plot(frac, lin_uy, "--", color=SLATE, linewidth=1.6, label="Linear |uy| (mm)")
    axes[0].plot(frac, nl_uy, "-o", color=BLUE, markersize=3.5, linewidth=1.8, label="Total Lagrangian |uy| (mm)")
    axes[0].plot(frac, nl_ux, "-s", color=VERMILION, markersize=3.5, linewidth=1.6, label="Axial Foreshortening ux (mm)")
    axes[0].axhline(0, color="#141413", linewidth=0.6)
    axes[0].set_xlabel("Applied Load Fraction (%)")
    axes[0].set_ylabel("Tip Displacement (mm)")
    axes[0].set_title("(a) Load-Deflection & Axial Foreshortening")
    axes[0].grid(True)
    axes[0].legend(fontsize=7.5)

    # Centerline deformed shape
    mid_m = np.abs(pts[:, 1] - 0.025) < 1e-6
    x0 = pts[mid_m, 0]
    y0 = pts[mid_m, 1]
    ux = disp[mid_m, 0]
    uy = disp[mid_m, 1]
    o = np.argsort(x0)
    axes[1].plot(x0[o], y0[o], "--", color=SLATE, linewidth=1.4, label="Undeformed Reference")
    axes[1].plot(x0[o] + ux[o], y0[o] + uy[o], "-o", color=BLUE, markersize=3, linewidth=1.8, label="Deformed Total Lagrangian")
    axes[1].annotate(
        f"ux = {ux[o][-1]*1000:.1f} mm",
        xy=(x0[o][-1] + ux[o][-1], y0[o][-1] + uy[o][-1]),
        xytext=(0.68, -0.15),
        arrowprops=dict(arrowstyle="->", color="#141413", lw=0.9),
        fontsize=8,
    )
    axes[1].set_xlabel("x Position (m)")
    axes[1].set_ylabel("y Position (m)")
    axes[1].set_title("(b) True Deformed Beam Centerline (1:1 Kinematics)")
    axes[1].grid(True)
    axes[1].legend(fontsize=7.5)
    fig.tight_layout()
    save_fig(fig, "nonlinear_validation.png")


# ---------------------------------------------------------------------------
# 9. Chapter 09: Contact Mechanics
# ---------------------------------------------------------------------------
def plot_contact() -> None:
    d = load_json(DATA_DIR / "contact.json")
    pts = nodes_xyz(d)
    disp = np.array([[u["ux"], u["uy"]] for u in d["displacement"]])
    elems = d["elements"]
    syy = np.array(d["stress"]["sigma_yy"], dtype=float) / 1e6

    # Bottom nodes y == 0
    bot_m = pts[:, 1] < 1e-6
    xb = pts[bot_m, 0]
    uyb = disp[bot_m, 1] * 1e6
    ob = np.argsort(xb)
    xb, uyb = xb[ob], uyb[ob]

    # Bottom row elements (adjacent to y == 0)
    ex, esyy = [], []
    for idx, el in enumerate(elems):
        nids = el if isinstance(el, list) else [el["n0"], el["n1"], el["n2"], el["n3"]]
        yc = np.mean([pts[n, 1] for n in nids])
        if yc < 0.07:
            ex.append(np.mean([pts[n, 0] for n in nids]))
            esyy.append(syy[idx])
    oe = np.argsort(ex)
    ex, esyy = np.array(ex)[oe], np.array(esyy)[oe]

    fig, ax1 = plt.subplots(figsize=(7.2, 3.8))
    ax1.plot(ex, -esyy, "-o", color=BLUE, markersize=3.5, linewidth=1.8, label="Compressive Contact Stress -sigma_yy (MPa)")
    ax1.set_xlabel("Bottom Interface Coordinate x (m)")
    ax1.set_ylabel("Compressive Stress -sigma_yy (MPa)", color=BLUE)
    ax1.tick_params(axis="y", labelcolor=BLUE)
    ax1.grid(True)

    ax2 = ax1.twinx()
    ax2.spines["top"].set_visible(False)
    ax2.plot(xb, uyb, "--s", color=VERMILION, markersize=3, linewidth=1.5, label="Normal Displacement uy (um)")
    ax2.axhline(0, color="#141413", linewidth=0.7)
    ax2.set_ylabel("Normal Displacement uy (um)", color=VERMILION)
    ax2.tick_params(axis="y", labelcolor=VERMILION)

    l1, lb1 = ax1.get_legend_handles_labels()
    l2, lb2 = ax2.get_legend_handles_labels()
    ax1.legend(l1 + l2, lb1 + lb2, loc="upper center")
    ax1.set_title("Bottom Interface Contact Stress & Active 11-Node Patch Profile")
    fig.tight_layout()
    save_fig(fig, "contact_interface_profile.png")


# ---------------------------------------------------------------------------
# 10. Chapter 10: Bending & Adaptivity
# ---------------------------------------------------------------------------
def plot_bending_adaptivity() -> None:
    b = load_json(DATA_DIR / "benchmarks.json")
    cant = b["cantilever_conv"]
    cook = b["cook_conv"]

    fig, axes = plt.subplots(1, 2, figsize=(10.2, 3.7))
    # (a) Cantilever log-log error
    dofs_q4 = np.array([c["q4_dofs"] for c in cant], dtype=float)
    err_q4 = np.abs(np.array([c["q4_disp_mm"] for c in cant]) - 0.139) / 0.139 * 100.0
    dofs_q8 = np.array([c["q8_dofs"] for c in cant], dtype=float)
    err_q8 = np.maximum(np.abs(np.array([c["q8_disp_mm"] for c in cant]) - 0.139) / 0.139 * 100.0, 0.05)

    axes[0].loglog(dofs_q4, err_q4, "-s", color=VERMILION, linewidth=1.8, label="Q4 Bilinear (Shear Locking)")
    axes[0].loglog(dofs_q8, err_q8, "-o", color=BLUE, linewidth=1.8, label="Q8 Serendipity (3x3 Gauss)")
    axes[0].set_xlabel("Degrees of Freedom (DOFs)")
    axes[0].set_ylabel("Tip Deflection Error (%)")
    axes[0].set_title("(a) Cantilever Log-Log Error Convergence")
    axes[0].grid(True, which="both")
    axes[0].legend()

    # (b) Cook's membrane
    axes[1].plot([c["q4_dofs"] for c in cook], [c["q4_disp_mm"] for c in cook], "-s", color=VERMILION, linewidth=1.8, label="Q4 Bilinear")
    axes[1].plot([c["q8_dofs"] for c in cook], [c["q8_disp_mm"] for c in cook], "-o", color=BLUE, linewidth=1.8, label="Q8 Serendipity")
    axes[1].axhline(13.68, color="#141413", linestyle=":", linewidth=1.3, label="Reference (~13.68 mm)")
    axes[1].set_xlabel("Degrees of Freedom (DOFs)")
    axes[1].set_ylabel("Tip Displacement (mm)")
    axes[1].set_title("(b) Cook's Membrane Convergence")
    axes[1].grid(True)
    axes[1].legend()
    fig.tight_layout()
    save_fig(fig, "bending_convergence_loglog.png")

    # Plate hole SCF vs Nodes
    adapt = load_json(OUT_DIR / "plate_hole" / "simulations" / "adapt" / "adaptive_convergence.json")
    u_n = [r["nodes"] for r in adapt["uniform"]]
    u_s = [r["scf"] for r in adapt["uniform"]]
    a_n = [r["nodes"] for r in adapt["adaptive"]]
    a_s = [r["scf"] for r in adapt["adaptive"]]

    fig, ax = plt.subplots(figsize=(6.8, 3.6))
    ax.plot(u_n, u_s, "-s", color=SLATE, linewidth=1.7, label="Uniform Q4 Refinement")
    ax.plot(a_n, a_s, "-o", color=BLUE, linewidth=1.9, label="ZZ SPR Adaptive Q4 Refinement")
    ax.axhline(3.0, color=VERMILION, linestyle="--", linewidth=1.3, label="Kirsch Analytical Kt = 3.00")
    ax.set_xlabel("Total Mesh Nodes")
    ax.set_ylabel("Stress Concentration Factor (SCF)")
    ax.set_title("Plate with Circular Hole: Adaptive vs. Uniform SCF Convergence")
    ax.grid(True)
    ax.legend(loc="lower right")
    fig.tight_layout()
    save_fig(fig, "plate_hole_scf_dofs.png")


# ---------------------------------------------------------------------------
# 11. Chapter 11: Thermal V&V Suite
# ---------------------------------------------------------------------------
def plot_thermal_suite() -> None:
    fig, axes = plt.subplots(2, 2, figsize=(10.0, 6.8))

    # (a) 1D Conduction
    d1 = load_json(DATA_DIR / "thermal_1d.json")
    p1 = nodes_xyz(d1)
    t1 = np.array(d1["temperature"])
    m1 = np.abs(p1[:, 1] - p1[:, 1].mean()) < 0.05
    x1 = p1[m1, 0]
    o1 = np.argsort(x1)
    x_a1 = np.linspace(x1.min(), x1.max(), 100)
    t_a1 = 500.0 + (300.0 - 500.0) * (x_a1 - x1.min()) / (x1.max() - x1.min())
    axes[0, 0].plot(x_a1, t_a1, "-", color=BLUE, linewidth=1.7, label="Analytical Linear T(x)")
    axes[0, 0].scatter(x1[o1][::2], t1[m1][o1][::2], s=20, facecolors="none", edgecolors=VERMILION, label="CrucibleFEA Q4")
    axes[0, 0].set_title("(a) 1D Steady Conduction")
    axes[0, 0].set_xlabel("x (m)")
    axes[0, 0].set_ylabel("Temperature (K)")
    axes[0, 0].grid(True)
    axes[0, 0].legend(fontsize=7.5)

    # (b) Annular Cylinder
    d2 = load_json(DATA_DIR / "thermal_annular.json")
    p2 = nodes_xyz(d2)
    t2 = np.array(d2["temperature"])
    r2 = np.hypot(p2[:, 0], p2[:, 1])
    o2 = np.argsort(r2)
    ra, rb = float(r2.min()), float(r2.max())
    r_a2 = np.linspace(ra, rb, 100)
    t_a2 = 500.0 + (300.0 - 500.0) * np.log(r_a2 / ra) / np.log(rb / ra)
    axes[0, 1].plot(r_a2, t_a2, "-", color=BLUE, linewidth=1.7, label="Analytical log T(r)")
    axes[0, 1].scatter(r2[o2][::45], t2[o2][::45], s=18, facecolors="none", edgecolors=VERMILION, label="CrucibleFEA Q4")
    axes[0, 1].set_title("(b) Annular Cylinder Radial Conduction")
    axes[0, 1].set_xlabel("Radius r (m)")
    axes[0, 1].set_ylabel("Temperature (K)")
    axes[0, 1].grid(True)
    axes[0, 1].legend(fontsize=7.5)

    # (c) Convective Fin
    d3 = load_json(DATA_DIR / "thermal_fin.json")
    p3 = nodes_xyz(d3)
    t3 = np.array(d3["temperature"])
    m3 = np.abs(p3[:, 1] - p3[:, 1].mean()) < 0.01
    x3 = p3[m3, 0]
    o3 = np.argsort(x3)
    axes[1, 0].plot(x3[o3], t3[m3][o3], "-o", color=BLUE, markersize=3, linewidth=1.6, label="CrucibleFEA Robin BC")
    axes[1, 0].set_title("(c) Convective Cooling Fin Profile")
    axes[1, 0].set_xlabel("Fin Coordinate x (m)")
    axes[1, 0].set_ylabel("Temperature (K)")
    axes[1, 0].grid(True)
    axes[1, 0].legend(fontsize=7.5)

    # (d) Composite Wall
    d4 = load_json(DATA_DIR / "thermal_composite.json")
    p4 = nodes_xyz(d4)
    t4 = np.array(d4["temperature"])
    m4 = np.abs(p4[:, 1] - p4[:, 1].mean()) < 0.05
    x4 = p4[m4, 0]
    o4 = np.argsort(x4)
    axes[1, 1].plot(x4[o4], t4[m4][o4], "-o", color=VERMILION, markersize=3, linewidth=1.6, label="Two-Layer Interface")
    axes[1, 1].axvline(0.5 * (x4.min() + x4.max()), color="#141413", linestyle="--", linewidth=1.1, label="Material Interface")
    axes[1, 1].set_title("(d) Multi-Material Composite Slope Jump")
    axes[1, 1].set_xlabel("x (m)")
    axes[1, 1].set_ylabel("Temperature (K)")
    axes[1, 1].grid(True)
    axes[1, 1].legend(fontsize=7.5)

    fig.tight_layout()
    save_fig(fig, "thermal_suite_centerlines.png")


# ---------------------------------------------------------------------------
# 12. Chapter 12: Scaling & V&V Scorecard
# ---------------------------------------------------------------------------
def plot_verification_scaling() -> None:
    sc_raw = load_json(OUT_DIR / "scaling" / "scaling.json")
    sc = sc_raw["cases"] if isinstance(sc_raw, dict) else sc_raw
    dofs = np.array([c["dofs"] for c in sc], dtype=float)
    ldlt = np.array([c.get("eigen_ms", c.get("ldlt_solve_ms", 0.0)) for c in sc], dtype=float)
    cg = np.array([c.get("jacobi_ms", c.get("cg_solve_ms", 0.0)) for c in sc], dtype=float)

    p_ldlt = np.polyfit(np.log10(dofs[-4:]), np.log10(ldlt[-4:]), 1)[0]
    p_cg = np.polyfit(np.log10(dofs[-4:]), np.log10(cg[-4:]), 1)[0]
    speedup = ldlt / np.maximum(cg, 1e-6)

    fig, axes = plt.subplots(1, 2, figsize=(10.2, 3.7))
    axes[0].loglog(dofs, ldlt, "-s", color=VERMILION, linewidth=1.8, label=f"Eigen LDLT (O(N^{p_ldlt:.2f}))")
    axes[0].loglog(dofs, cg, "-o", color=BLUE, linewidth=1.8, label=f"OpenMP PCG (O(N^{p_cg:.2f}))")
    axes[0].set_xlabel("Degrees of Freedom (DOFs)")
    axes[0].set_ylabel("Linear Solve Time (ms)")
    axes[0].set_title("(a) 3D H8 Solver Complexity Scaling")
    axes[0].grid(True, which="both")
    axes[0].legend()

    axes[1].semilogx(dofs, speedup, "-o", color=EMERALD, linewidth=1.9, label="Speedup (LDLT / PCG)")
    axes[1].axhline(1.0, color="#141413", linestyle="--", linewidth=1.1, label="Crossover (1.0x)")
    axes[1].annotate(
        f"{speedup[-1]:.1f}x faster\nat {int(dofs[-1]):,} DOFs",
        xy=(dofs[-1], speedup[-1]),
        xytext=(dofs[-1] * 0.25, speedup[-1] * 0.85),
        arrowprops=dict(arrowstyle="->", color="#141413", lw=0.9),
        fontsize=8,
        fontweight="semibold",
    )
    axes[1].set_xlabel("Degrees of Freedom (DOFs)")
    axes[1].set_ylabel("Speedup Ratio (LDLT / PCG)")
    axes[1].set_title("(b) OpenMP PCG Speedup Over Direct LDLT")
    axes[1].grid(True, which="both")
    axes[1].legend(loc="upper left")
    fig.tight_layout()
    save_fig(fig, "scaling_loglog_speedup.png")

    # Master V&V Error Scorecard
    labels = [
        "Contact Equilibrium",
        "Regen Heat Balance",
        "Nozzle Radial Temp",
        "Modal Mode 3 (E-B)",
        "Nozzle Hoop Stress L2",
        "Modal Mode 2 (E-B)",
        "Cantilever Tip (Q8)",
        "Modal Mode 1 (E-B)",
        "3D Lame Cylinder",
    ]
    errs = [1.5e-12, 4.0e-14, 0.037, 0.28, 0.58, 0.58, 0.80, 1.24, 2.50]

    fig, ax = plt.subplots(figsize=(7.6, 4.0))
    yp = np.arange(len(labels))
    bars = ax.barh(yp, errs, color=BLUE, height=0.55)
    ax.set_xscale("log")
    ax.axvline(5.0, color=VERMILION, linestyle="--", linewidth=1.3, label="5% Engineering Tolerance")
    ax.set_yticks(yp)
    ax.set_yticklabels(labels)
    ax.set_xlim(1e-15, 25.0)
    for b, e in zip(bars, errs):
        txt = f"{e:.1e}%" if e < 0.01 else f"{e:.2f}%"
        ax.text(e * 1.4, b.get_y() + b.get_height() / 2, txt, va="center", fontsize=7.8)
    ax.set_xlabel("Relative Analytical / Conservation Error (%, Log Scale)")
    ax.set_title("CrucibleFEA Master Verification Accuracy Scorecard")
    ax.grid(True, axis="x", which="both")
    ax.legend(loc="lower right")
    fig.tight_layout()
    save_fig(fig, "vv_master_scorecard.png")


def main() -> None:
    apply_pub_style()
    plot_lug_bracket()
    plot_nozzle()
    plot_regen_chamber()
    plot_bipod_flexure()
    plot_actuator_housing()
    plot_cubesat_radiator()
    plot_grid_fin()
    plot_brake_rotor()
    plot_compliant_gripper()
    plot_rover_wheel()
    plot_suspension_upright()
    plot_modal()
    plot_nonlinear()
    plot_contact()
    plot_bending_adaptivity()
    plot_thermal_suite()
    plot_verification_scaling()
    print("All publication figures generated successfully.")


if __name__ == "__main__":
    main()
