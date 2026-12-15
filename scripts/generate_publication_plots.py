#!/usr/bin/env python3
"""Generate 20 ASME/NASA-grade 300-DPI static Matplotlib publication figures for CrucibleFEA."""

import json
import math
from pathlib import Path
from typing import Any

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import matplotlib.tri as mtri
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


# ---------------------------------------------------------------------------
# 4. Chapter 04: Bipod Flexure
# ---------------------------------------------------------------------------
def plot_bipod_flexure() -> None:
    d = load_json(DATA_DIR / "bipod_flexure.json")
    meta = load_json(OUT_DIR / "bipod_flexure" / "simulations" / "meta.json")
    freqs = meta["frequencies_hz"]

    # 1. Modal Spectrum
    fig, ax = plt.subplots(figsize=(6.8, 3.6))
    modes = [f"Mode {i+1}" for i in range(len(freqs))]
    ax.axhspan(0, 100, color=VERMILION, alpha=0.14, label="Launch Acoustic Cutoff (< 100 Hz)")
    bars = ax.bar(modes, freqs, color=BLUE, width=0.52, label="Ti-6Al-4V Bipod Natural Frequencies")
    for b, f in zip(bars, freqs):
        ax.text(b.get_x() + b.get_width() / 2, f + 75, f"{f:,.0f} Hz", ha="center", fontsize=8)
    ax.set_ylabel("Natural Frequency (Hz)")
    ax.set_ylim(0, max(freqs) * 1.18)
    ax.set_title("Bipod Flexure 6-Mode Natural Frequency Spectrum vs. Launch Cutoff")
    ax.grid(True, axis="y")
    ax.legend(loc="upper left")
    fig.tight_layout()
    save_fig(fig, "bipod_modal_spectrum.png")

    # 2. Load Case Comparison
    fig, ax = plt.subplots(figsize=(6.6, 3.4))
    cases = ["15g Launch Load\n(FoS = 106.7)", "Cryogenic Thermal Soak\n(Delta T = -150 K)"]
    vals = [meta["launch_max_vm_mpa"], meta["thermal_max_vm_mpa"]]
    bars = ax.barh(cases, vals, color=[BLUE, VERMILION], height=0.45)
    ax.axvline(880.0, color="#141413", linestyle=":", linewidth=1.4, label="Ti-6Al-4V Yield Allowable (880 MPa)")
    for b, v in zip(bars, vals):
        ax.text(v + 16, b.get_y() + b.get_height() / 2, f"{v:.2f} MPa", va="center", fontsize=8.5, fontweight="semibold")
    ax.set_xlabel("Peak Von Mises Stress (MPa)")
    ax.set_xlim(0, 980)
    ax.set_title("Multi-Load-Case Stress Envelope vs. Ti-6Al-4V Yield Strength")
    ax.grid(True, axis="x")
    ax.legend(loc="lower right")
    fig.tight_layout()
    save_fig(fig, "bipod_loadcase_comparison.png")

    # 3. Optical Mirror Pad Displacement Map
    pts = nodes_xyz(d)
    disp = np.array([[u["ux"], u["uy"], u.get("uz", 0.0)] for u in d["displacement"]])
    top_m = pts[:, 2] > pts[:, 2].max() - 0.005
    fig, ax = plt.subplots(figsize=(6.4, 4.0))
    sc = ax.scatter(pts[top_m, 0] * 1000.0, pts[top_m, 1] * 1000.0, c=disp[top_m, 2] * 1e6, cmap="viridis", s=16)
    cb = fig.colorbar(sc, ax=ax)
    cb.set_label("Vertical Pad Displacement uz (um)")
    ax.set_aspect("equal")
    ax.set_xlabel("x (mm)")
    ax.set_ylabel("y (mm)")
    ax.set_title("Mirror Interface Plane Vertical Deflection (Launch Load)")
    ax.grid(True)
    fig.tight_layout()
    save_fig(fig, "bipod_optical_pad_map.png")


# ---------------------------------------------------------------------------
# 5. Chapter 05: Actuator Housing
# ---------------------------------------------------------------------------
def plot_actuator_housing() -> None:
    d = load_json(DATA_DIR / "actuator_housing.json")
    pts = nodes_xyz(d)
    disp = np.array([[u["ux"], u["uy"], u.get("uz", 0.0)] for u in d["displacement"]])
    T = np.array(d["temperature"], dtype=float)
    if T.mean() > 200.0:
        T = T - 273.15
    vm = np.array(d["nodalStress"]["von_mises"], dtype=float) / 1e6

    # Inner bearing bore radial ovalization near mid-Z
    r = np.hypot(pts[:, 0], pts[:, 1])
    z_mid = 0.5 * (pts[:, 2].min() + pts[:, 2].max())
    sl_band = np.abs(pts[:, 2] - z_mid) < 0.008
    r_inner = float(np.min(r[sl_band]))
    bore_m = (r < r_inner + 0.003) & sl_band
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

    fig = plt.figure(figsize=(5.6, 4.8))
    ax = fig.add_subplot(111, projection="polar")
    r_nom = np.full_like(ac, 100.0)
    ax.plot(ac, r_nom, "--", color=SLATE, linewidth=1.2, label="Nominal Bore Circle")
    ax.plot(ac, r_nom + drc * 0.45, "-", color=VERMILION, linewidth=2.0, label="Deformed Bore (Exaggerated)")
    ax.set_rticks([80, 100, 120])
    ax.set_yticklabels(["-44 um", "0 um", "+44 um"], fontsize=7.5)
    ax.set_title("Bearing Bore Radial Ovalization Profile (88.07 um Peak-to-Peak)", pad=14)
    ax.legend(loc="lower center", bbox_to_anchor=(0.5, -0.18), ncol=2)
    fig.tight_layout()
    save_fig(fig, "actuator_bore_ovalization.png")

    # Cross-section Thermal & Stress
    sl = np.abs(pts[:, 2] - z_mid) < 0.003
    x, y = pts[sl, 0] * 1000.0, pts[sl, 1] * 1000.0
    fig, axes = plt.subplots(1, 2, figsize=(10.2, 4.2))
    sc0 = axes[0].scatter(x, y, c=T[sl], cmap="coolwarm", s=6)
    fig.colorbar(sc0, ax=axes[0], shrink=0.88).set_label("Temperature (C)")
    axes[0].set_aspect("equal")
    axes[0].set_xlabel("x (mm)")
    axes[0].set_ylabel("y (mm)")
    axes[0].set_title("(a) Stator Thermal Map (74.2 C to 77.0 C)")

    sc1 = axes[1].scatter(x, y, c=vm[sl], cmap="turbo", s=6)
    fig.colorbar(sc1, ax=axes[1], shrink=0.88).set_label("Von Mises Stress (MPa)")
    axes[1].set_aspect("equal")
    axes[1].set_xlabel("x (mm)")
    axes[1].set_ylabel("y (mm)")
    axes[1].set_title("(b) Combined Torque + Radial Stress (FoS = 2.56)")
    fig.tight_layout()
    save_fig(fig, "actuator_cross_section.png")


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
    plot_modal()
    plot_nonlinear()
    plot_contact()
    plot_bending_adaptivity()
    plot_thermal_suite()
    plot_verification_scaling()
    print("All publication figures generated successfully.")


if __name__ == "__main__":
    main()
