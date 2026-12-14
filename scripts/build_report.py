#!/usr/bin/env python3
"""
Single-source-of-truth Phase C report generator for CrucibleFEA:
1. Meshes cad/*.geo with gmsh (-3 -order 2 -format msh4)
2. Runs FEA_LugBracket, FEA_NozzleThermoelastic, FEA_Scaling
3. Generates 150 DPI matplotlib plots for docs/assets/images/
4. Writes output/vv_summary.json
"""

import json
import os
import subprocess
import xml.etree.ElementTree as ET
from collections import Counter
import numpy as np
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.patches import Circle, Rectangle


def export_t10_web_json(vtu_path, out_json_path, case_name):
    """Extract exterior T6 surface triangles (4x subdivided) + nodal fields from a T10 .vtu file."""
    tree = ET.parse(vtu_path)
    root = tree.getroot()
    piece = root.find('.//Piece')

    # Points
    pts_arr = piece.find('./Points/DataArray').text.split()
    n_pts = len(pts_arr) // 3
    nodes = [
        {'x': float(pts_arr[3 * i]), 'y': float(pts_arr[3 * i + 1]), 'z': float(pts_arr[3 * i + 2])}
        for i in range(n_pts)
    ]

    # PointData: Displacement & optional Temperature
    disp_el = piece.find('./PointData/DataArray[@Name="Displacement"]')
    disp_vals = disp_el.text.split() if disp_el is not None else []
    displacement = [
        {'ux': float(disp_vals[3 * i]), 'uy': float(disp_vals[3 * i + 1]), 'uz': float(disp_vals[3 * i + 2])}
        for i in range(n_pts)
    ] if disp_vals else [{'ux': 0.0, 'uy': 0.0, 'uz': 0.0} for _ in range(n_pts)]

    temp_el = piece.find('./PointData/DataArray[@Name="Temperature"]')
    temperature = [float(v) for v in temp_el.text.split()] if temp_el is not None else None

    # Cells (VTK type 24 = T10)
    conn_vals = [int(v) for v in piece.find('./Cells/DataArray[@Name="connectivity"]').text.split()]
    off_vals = [int(v) for v in piece.find('./Cells/DataArray[@Name="offsets"]').text.split()]
    type_vals = [int(v) for v in piece.find('./Cells/DataArray[@Name="types"]').text.split()]

    t10_cells = []
    prev_off = 0
    for off, ctype in zip(off_vals, type_vals):
        if ctype == 24:
            t10_cells.append(conn_vals[prev_off:off])
        prev_off = off

    # CellData stresses
    def get_cell_arr(name):
        el = piece.find(f'./CellData/DataArray[@Name="{name}"]')
        return [float(v) for v in el.text.split()] if el is not None else [0.0] * len(t10_cells)

    vm_c = get_cell_arr('VonMises')
    sxx_c = get_cell_arr('SigmaXX')
    syy_c = get_cell_arr('SigmaYY')
    szz_c = get_cell_arr('SigmaZZ')
    sxy_c = get_cell_arr('SigmaXY')

    # Nodal averaging from incident T10 cells
    sums = [[0.0, 0.0, 0.0, 0.0, 0.0, 0] for _ in range(n_pts)]
    for e_idx, cell in enumerate(t10_cells):
        for nid in cell:
            sums[nid][0] += vm_c[e_idx]
            sums[nid][1] += sxx_c[e_idx]
            sums[nid][2] += syy_c[e_idx]
            sums[nid][3] += szz_c[e_idx]
            sums[nid][4] += sxy_c[e_idx]
            sums[nid][5] += 1

    nodal_stress = {
        'von_mises': [s[0] / max(s[5], 1) for s in sums],
        'sigma_xx': [s[1] / max(s[5], 1) for s in sums],
        'sigma_yy': [s[2] / max(s[5], 1) for s in sums],
        'sigma_zz': [s[3] / max(s[5], 1) for s in sums],
        'sigma_xy': [s[4] / max(s[5], 1) for s in sums],
    }

    # Exterior T6 faces from T10 cells (VTK ordering: 4:(0-1), 5:(1-2), 6:(2-0), 7:(0-3), 8:(1-3), 9:(2-3))
    face_specs = [
        (0, 2, 1, 6, 5, 4),
        (0, 1, 3, 4, 8, 7),
        (1, 2, 3, 5, 9, 8),
        (0, 3, 2, 7, 9, 6),
    ]
    face_counts = Counter()
    face_map = {}
    for cell in t10_cells:
        for f0, f1, f2, m01, m12, m20 in face_specs:
            c0, c1, c2 = cell[f0], cell[f1], cell[f2]
            key = tuple(sorted((c0, c1, c2)))
            face_counts[key] += 1
            face_map[key] = (c0, c1, c2, cell[m01], cell[m12], cell[m20])

    surface_triangles = []
    for key, cnt in face_counts.items():
        if cnt == 1:
            c0, c1, c2, m01, m12, m20 = face_map[key]
            surface_triangles.append([c0, m01, m20])
            surface_triangles.append([m01, c1, m12])
            surface_triangles.append([m20, m12, c2])
            surface_triangles.append([m01, m12, m20])

    max_disp = max(
        (d['ux']**2 + d['uy']**2 + d['uz']**2) ** 0.5 for d in displacement
    ) if displacement else 0.0

    web_data = {
        'meta': {
            'case': case_name,
            'nodes': n_pts,
            'elements': len(t10_cells),
            'surfaceTriangles': len(surface_triangles),
            'maxDisplacement': max_disp,
            'maxStress': max(vm_c) if vm_c else 0.0,
        },
        'nodes': nodes,
        'surface_triangles': surface_triangles,
        'displacement': displacement,
        'nodalStress': nodal_stress,
    }
    if temperature is not None:
        web_data['temperature'] = temperature

    os.makedirs(os.path.dirname(out_json_path), exist_ok=True)
    with open(out_json_path, 'w') as f:
        json.dump(web_data, f)
    print(f'  Exported 3D web JSON: {out_json_path} ({n_pts} nodes, {len(surface_triangles)} surface tris)')


def run_cmd(cmd):
    print(f'Running: {" ".join(cmd)}')
    subprocess.run(cmd, check=True)


def load_json(path):
    with open(path) as f:
        return json.load(f)


def plot_lug_bracket():
    es = load_json('output/lug_bracket/simulations/element_stress.json')
    meta = load_json('output/lug_bracket/simulations/meta.json')
    cx = np.array(es['cx']) * 1e3
    cy = np.array(es['cy']) * 1e3
    vm = np.array(es['von_mises_mpa'])

    # Sort so highest-stress elements draw on top
    order = np.argsort(vm)
    cx, cy, vm = cx[order], cy[order], vm[order]

    img_dir = 'docs/assets/images/lug_bracket/simulations'
    os.makedirs(img_dir, exist_ok=True)

    fig, ax = plt.subplots(figsize=(8.2, 4.5))
    sc = ax.scatter(cx, cy, c=vm, cmap='turbo', s=18, alpha=0.9, edgecolors='none')
    cbar = plt.colorbar(sc, ax=ax)
    cbar.set_label('Von Mises Stress (MPa)')

    # Draw CAD outline
    ax.plot([0, 60], [-25, -25], 'k-', lw=1.2)
    ax.plot([0, 60], [25, 25], 'k-', lw=1.2)
    ax.plot([0, 0], [-25, 25], 'k-', lw=1.5, label='Fixed Base (x=0)')
    th = np.linspace(-np.pi / 2, np.pi / 2, 100)
    ax.plot(60 + 25 * np.cos(th), 25 * np.sin(th), 'k-', lw=1.2)
    bore = Circle((60, 0), 12, fill=False, edgecolor='k', lw=1.4)
    ax.add_patch(bore)

    peak_idx = np.argmax(vm)
    ax.annotate(f"Peak: {meta['max_von_mises_mpa']:.1f} MPa\n(K_tn = {meta['scf_ktn']:.2f}, FoS = {meta['fos']:.2f})",
                xy=(cx[peak_idx], cy[peak_idx]), xytext=(15, 16),
                arrowprops=dict(arrowstyle='->', color='#111111', lw=1.2),
                fontsize=9, bbox=dict(boxstyle='round,pad=0.3', fc='white', ec='#333333', alpha=0.9))

    ax.set_aspect('equal')
    ax.set_xlim(-4, 90)
    ax.set_ylim(-30, 30)
    ax.set_xlabel('x (mm)')
    ax.set_ylabel('y (mm)')
    ax.set_title(f"3D Aerospace 7075-T6 Lug Bracket (T10, {meta['elements']} elems, F = 15 kN)")
    plt.tight_layout()
    plt.savefig(os.path.join(img_dir, 'lug_bracket_stress.png'), dpi=150, bbox_inches='tight')
    plt.close()
    print('  Saved lug_bracket_stress.png')
    return meta


def plot_nozzle_thermoelastic():
    prof = load_json('output/nozzle_thermoelastic/simulations/radial_profile.json')
    meta = load_json('output/nozzle_thermoelastic/simulations/meta.json')

    img_dir = 'docs/assets/images/nozzle_thermoelastic/simulations'
    os.makedirs(img_dir, exist_ok=True)

    a, b, Ti, To = 0.050, 0.062, 900.0, 350.0
    r_ana = np.linspace(a, b, 200)
    T_ana = To + (Ti - To) * np.log(b / r_ana) / np.log(b / a)

    # 1. Temperature profile
    fig, ax = plt.subplots(figsize=(7.5, 4.5))
    ax.plot(r_ana * 1e3, T_ana, 'k-', lw=2.0, label='Analytical Logarithmic Profile')
    nr = np.array(prof['node_r']) * 1e3
    nT = np.array(prof['node_T'])
    stride = max(1, len(nr) // 250)
    ax.scatter(nr[::stride], nT[::stride], c='#c0392b', s=14, alpha=0.75, label='CrucibleFEA 3D T10')
    ax.set_xlabel('Radius r (mm)')
    ax.set_ylabel('Temperature (K)')
    ax.set_title(f"3D Rocket Chamber Wall Temperature (Max error: {meta['max_temp_error_pct']:.3f}%)")
    ax.grid(True, alpha=0.3)
    ax.legend()
    plt.tight_layout()
    plt.savefig(os.path.join(img_dir, 'nozzle_temperature.png'), dpi=150, bbox_inches='tight')
    plt.close()
    print('  Saved nozzle_temperature.png')

    # 2. Thermoelastic radial & hoop stress validation
    er = np.array(prof['elem_r']) * 1e3
    order = np.argsort(er)
    er = er[order]
    sr_f = np.array(prof['sigma_r_fea_mpa'])[order]
    st_f = np.array(prof['sigma_theta_fea_mpa'])[order]
    sr_a = np.array(prof['sigma_r_ana_mpa'])[order]
    st_a = np.array(prof['sigma_theta_ana_mpa'])[order]

    fig, ax = plt.subplots(figsize=(7.8, 4.8))
    ax.plot(er, st_a, 'b-', lw=2.0, label='Hoop Stress (Analytical)')
    ax.plot(er, sr_a, 'g-', lw=2.0, label='Radial Stress (Analytical)')
    stride_e = max(1, len(er) // 180)
    ax.scatter(er[::stride_e], st_f[::stride_e], c='#1f4e79', s=14, alpha=0.7, label='Hoop Stress (3D T10 FEA)')
    ax.scatter(er[::stride_e], sr_f[::stride_e], c='#1e8449', s=14, alpha=0.7, label='Radial Stress (3D T10 FEA)')
    ax.axhline(0, color='k', lw=0.8, ls=':')
    ax.set_xlabel('Radius r (mm)')
    ax.set_ylabel('Stress (MPa)')
    ax.set_title(f"Coupled 3D Thermoelastic Stress (Hoop L2 Error: {meta['hoop_l2_error_pct']:.2f}%)")
    ax.grid(True, alpha=0.3)
    ax.legend()
    plt.tight_layout()
    plt.savefig(os.path.join(img_dir, 'nozzle_stress_validation.png'), dpi=150, bbox_inches='tight')
    plt.close()
    print('  Saved nozzle_stress_validation.png')
    return meta


def plot_scaling():
    rows = load_json('output/scaling/scaling.json')
    img_dir = 'docs/assets/images/scaling'
    os.makedirs(img_dir, exist_ok=True)

    dofs = [r['dofs'] for r in rows]
    eig = [r['eigen_ms'] for r in rows]
    jac = [r['jacobi_ms'] for r in rows]
    blk = [r['block_ms'] for r in rows]
    jit = [r['jacobi_it'] for r in rows]
    bit = [r['block_it'] for r in rows]

    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(11, 4.3))

    ax1.loglog(dofs, eig, 'r-o', lw=2.0, label='Eigen SimplicialLDLT (Direct)')
    ax1.loglog(dofs, jac, 'b-s', lw=2.0, label='CG + Jacobi (OpenMP SpMV)')
    ax1.loglog(dofs, blk, 'g--^', lw=1.8, label='CG + Block Jacobi')
    ax1.set_xlabel('Degrees of Freedom (DOFs)')
    ax1.set_ylabel('Total Solve Time (ms)')
    ax1.set_title('3D Solver Scaling: Direct vs Iterative')
    ax1.grid(True, which='both', alpha=0.3)
    ax1.legend(fontsize=8.5)

    ax2.plot(dofs, jit, 'b-s', lw=2.0, label='CG + Jacobi')
    ax2.plot(dofs, bit, 'g--^', lw=1.8, label='CG + Block Jacobi')
    ax2.set_xlabel('Degrees of Freedom (DOFs)')
    ax2.set_ylabel('CG Iterations to 1e-10')
    ax2.set_title('Iterative Convergence vs Problem Size')
    ax2.grid(True, alpha=0.3)
    ax2.legend(fontsize=8.5)

    plt.tight_layout()
    plt.savefig(os.path.join(img_dir, 'scaling_benchmark.png'), dpi=150, bbox_inches='tight')
    plt.close()
    print('  Saved scaling_benchmark.png')
    return rows


def main():
    run_cmd(['gmsh', 'cad/lug_bracket.geo', '-3', '-order', '2', '-format', 'msh4', '-o', 'cad/lug_bracket.msh'])
    run_cmd(['gmsh', 'cad/nozzle_section.geo', '-3', '-order', '2', '-format', 'msh4', '-o', 'cad/nozzle_section.msh'])
    run_cmd(['./build/FEA_LugBracket'])
    run_cmd(['./build/FEA_NozzleThermoelastic'])
    run_cmd(['./build/FEA_Scaling'])

    lug_meta = plot_lug_bracket()
    noz_meta = plot_nozzle_thermoelastic()
    scaling_rows = plot_scaling()

    export_t10_web_json('output/lug_bracket/simulations/result.vtu',
                        'docs/assets/data/lug_bracket.json', 'lug_bracket')
    export_t10_web_json('output/nozzle_thermoelastic/simulations/result.vtu',
                        'docs/assets/data/nozzle_thermoelastic.json', 'nozzle_thermoelastic')

    summary = {
        'lug_bracket': lug_meta,
        'nozzle_thermoelastic': noz_meta,
        'scaling': scaling_rows,
    }
    os.makedirs('output', exist_ok=True)
    with open('output/vv_summary.json', 'w') as f:
        json.dump(summary, f, indent=2)
    print('Report generation complete: output/vv_summary.json')


if __name__ == '__main__':
    main()
