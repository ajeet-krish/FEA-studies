#!/usr/bin/env python3
"""
Extended plotting helpers for CrucibleFEA:
- Thermal cases (temperature, heat flux, analytical comparisons, thermal stress)
- Adaptive refinement (adaptive mesh & SCF convergence)
- Modal analysis (mode shapes & frequencies)
- Geometric nonlinearity (load-displacement curve & deformed shape)
- Contact mechanics (deformed contact & Von Mises stress)
"""

import json
import os
import numpy as np
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.tri import Triangulation
from matplotlib.collections import PolyCollection


def _load_json(path):
    with open(path) as f:
        return json.load(f)


def _triangulate_mesh(mesh_data):
    nodes = mesh_data['nodes']
    x = np.array([n['x'] for n in nodes])
    y = np.array([n['y'] for n in nodes])
    tris = []
    quad_polys = []
    for e in mesh_data.get('quad_elements', []):
        ids = [e['n0'], e['n1'], e['n2'], e['n3']]
        tris.append([ids[0], ids[1], ids[2]])
        tris.append([ids[0], ids[2], ids[3]])
        quad_polys.append([(x[i], y[i]) for i in ids])
    for e in mesh_data.get('quad8_elements', []):
        ids = [e['n0'], e['n1'], e['n2'], e['n3']]
        tris.append([ids[0], ids[1], ids[2]])
        tris.append([ids[0], ids[2], ids[3]])
        quad_polys.append([(x[i], y[i]) for i in ids])
    for e in mesh_data.get('tri_elements', []):
        ids = [e['n0'], e['n1'], e['n2']]
        tris.append(ids)
        quad_polys.append([(x[i], y[i]) for i in ids])
    triang = Triangulation(x, y, np.array(tris)) if tris else None
    return triang, x, y, quad_polys


def _centroids(mesh_data, x, y):
    cx, cy = [], []
    for e in mesh_data.get('quad_elements', []):
        ids = [e['n0'], e['n1'], e['n2'], e['n3']]
        cx.append(np.mean(x[ids]))
        cy.append(np.mean(y[ids]))
    for e in mesh_data.get('tri_elements', []):
        ids = [e['n0'], e['n1'], e['n2']]
        cx.append(np.mean(x[ids]))
        cy.append(np.mean(y[ids]))
    return np.array(cx), np.array(cy)


def plot_thermal_cases(outdir_base, image_dir):
    thermal_cases = [
        'thermal_1d',
        'thermal_annular',
        'thermal_heat_gen',
        'thermal_fin',
        'thermal_composite',
        'thermal_stress',
    ]

    for case in thermal_cases:
        sim_dir = os.path.join(outdir_base, case, 'simulations')
        mesh_path = os.path.join(sim_dir, 'mesh.json')
        temp_path = os.path.join(sim_dir, 'temperature.json')
        flux_path = os.path.join(sim_dir, 'heat_flux.json')
        if not (os.path.exists(mesh_path) and os.path.exists(temp_path)):
            print(f'Skipping {case}: missing mesh.json or temperature.json')
            continue

        print(f'\nProcessing {case}:')
        img_out = os.path.join(image_dir, case, 'simulations')
        os.makedirs(img_out, exist_ok=True)

        mesh_data = _load_json(mesh_path)
        T = np.array(_load_json(temp_path)['temperature'])
        triang, x, y, polys = _triangulate_mesh(mesh_data)

        # 1. Temperature contour
        fig, ax = plt.subplots(figsize=(8, 4.5))
        tcf = ax.tricontourf(triang, T, levels=24, cmap='inferno')
        cbar = plt.colorbar(tcf, ax=ax)
        cbar.set_label('Temperature (K)')
        ax.set_aspect('equal')
        ax.set_xlabel('x (m)')
        ax.set_ylabel('y (m)')
        ax.set_title(f'{case.replace("_", " ").title()} - Temperature Field')
        plt.tight_layout()
        plt.savefig(os.path.join(img_out, f'{case}_temperature.png'), dpi=150, bbox_inches='tight')
        plt.close()
        print(f'  Saved {case}_temperature.png')

        # 2. Heat flux plot (for cases that have heat_flux.json)
        if os.path.exists(flux_path) and case in ('thermal_1d', 'thermal_annular', 'thermal_heat_gen'):
            hf = _load_json(flux_path)
            qx = np.array(hf['heat_flux_x'])
            qy = np.array(hf['heat_flux_y'])
            qmag = np.sqrt(qx**2 + qy**2)
            cx, cy = _centroids(mesh_data, x, y)

            fig, ax = plt.subplots(figsize=(8, 4.5))
            pc = PolyCollection(polys, array=qmag, cmap='viridis', edgecolors='none')
            ax.add_collection(pc)
            ax.autoscale()
            cbar = plt.colorbar(pc, ax=ax)
            cbar.set_label('Heat Flux Magnitude |q| (W/m^2)')
            stride = max(1, len(cx) // 120)
            ax.quiver(cx[::stride], cy[::stride], qx[::stride], qy[::stride],
                      color='white', alpha=0.85, scale_units='xy', width=0.004)
            ax.set_aspect('equal')
            ax.set_xlabel('x (m)')
            ax.set_ylabel('y (m)')
            ax.set_title(f'{case.replace("_", " ").title()} - Heat Flux')
            plt.tight_layout()
            plt.savefig(os.path.join(img_out, f'{case}_heat_flux.png'), dpi=150, bbox_inches='tight')
            plt.close()
            print(f'  Saved {case}_heat_flux.png')

        # 3. Cooling fin analytical validation profile
        if case == 'thermal_fin':
            L, H = 1.0, 0.05
            T_base, T_inf, h_conv, k = 400.0, 300.0, 25.0, 237.0
            m_fin = np.sqrt(h_conv / (k * H))
            xs_ana = np.linspace(0, L, 200)
            Ts_ana = T_inf + (T_base - T_inf) * np.cosh(m_fin * (L - xs_ana)) / np.cosh(m_fin * L)

            mid_mask = np.abs(y - H * 0.5) < (H * 0.3)
            order = np.argsort(x[mid_mask])
            fig, ax = plt.subplots(figsize=(7.5, 4.5))
            ax.plot(xs_ana, Ts_ana, 'k-', lw=2, label='Analytical 1D cosh profile')
            ax.plot(x[mid_mask][order], T[mid_mask][order], 'ro', ms=4, label='CrucibleFEA Q4')
            ax.set_xlabel('x (m)')
            ax.set_ylabel('Temperature (K)')
            ax.set_title('Convective Cooling Fin: FEA vs Analytical')
            ax.grid(True, alpha=0.3)
            ax.legend()
            plt.tight_layout()
            plt.savefig(os.path.join(img_out, 'thermal_fin_validation.png'), dpi=150, bbox_inches='tight')
            plt.close()
            print('  Saved thermal_fin_validation.png')

        # 4. Multi-material interface profile
        if case == 'thermal_composite':
            mid_y = 0.5 * (np.min(y) + np.max(y))
            tol_y = 0.15 * (np.max(y) - np.min(y))
            mask = np.abs(y - mid_y) <= tol_y
            # Average by unique x
            ux = np.unique(np.round(x[mask], 6))
            ut = [np.mean(T[mask & (np.abs(x - xi) < 1e-5)]) for xi in ux]

            fig, ax = plt.subplots(figsize=(7.5, 4.5))
            ax.plot(ux, ut, 'b-o', ms=4, lw=2, label='CrucibleFEA Q4')
            ax.axvline(0.5, color='r', ls='--', lw=1.5, label='Interface (x=0.5 m, T=333.7 K)')
            ax.set_xlabel('x (m)')
            ax.set_ylabel('Temperature (K)')
            ax.set_title('Multi-Material Plate: Temperature Profile Across Interface')
            ax.grid(True, alpha=0.3)
            ax.legend()
            plt.tight_layout()
            plt.savefig(os.path.join(img_out, 'thermal_composite_interface.png'), dpi=150, bbox_inches='tight')
            plt.close()
            print('  Saved thermal_composite_interface.png')

        # 5. Thermal stress deformation & Von Mises stress
        if case == 'thermal_stress':
            disp = _load_json(os.path.join(sim_dir, 'displacement.json'))['nodes']
            stress = _load_json(os.path.join(sim_dir, 'stress.json'))['elements']
            ux = np.array([d['ux'] for d in disp])
            uy = np.array([d['uy'] for d in disp])
            vm = np.array([s['von_mises'] for s in stress]) / 1e6  # MPa
            umag = np.sqrt(ux**2 + uy**2)
            scale = 0.1 * (np.max(x) - np.min(x)) / max(np.max(umag), 1e-12)
            xd = x + scale * ux
            yd = y + scale * uy

            fig, ax = plt.subplots(figsize=(8, 4.5))
            for poly in polys:
                px, py = zip(*(list(poly) + [poly[0]]))
                ax.plot(px, py, color='#cccccc', lw=0.5)
            def_polys = [[(xd[e[k]], yd[e[k]]) for k in ('n0', 'n1', 'n2', 'n3')]
                         for e in mesh_data['quad_elements']]
            elem_umag = np.array([
                np.mean([umag[e[k]] for k in ('n0', 'n1', 'n2', 'n3')]) * 1e3
                for e in mesh_data['quad_elements']
            ])
            pc = PolyCollection(def_polys, array=elem_umag, cmap='viridis', edgecolors='#333333', linewidths=0.4)
            ax.add_collection(pc)
            ax.autoscale()
            cbar = plt.colorbar(pc, ax=ax)
            cbar.set_label('Displacement Magnitude (mm)')
            ax.set_aspect('equal')
            ax.set_xlabel('x (m)')
            ax.set_ylabel('y (m)')
            ax.set_title(f'Thermoelastic Deformation (scale {scale:.0f}x)')
            plt.tight_layout()
            plt.savefig(os.path.join(img_out, 'thermal_stress_deformation.png'), dpi=150, bbox_inches='tight')
            plt.close()
            print('  Saved thermal_stress_deformation.png')

            fig, ax = plt.subplots(figsize=(8, 4.5))
            pc = PolyCollection(polys, array=vm, cmap='turbo', edgecolors='none')
            ax.add_collection(pc)
            ax.autoscale()
            cbar = plt.colorbar(pc, ax=ax)
            cbar.set_label('Von Mises Stress (MPa)')
            ax.set_aspect('equal')
            ax.set_xlabel('x (m)')
            ax.set_ylabel('y (m)')
            ax.set_title('Thermoelastic Bending - Von Mises Stress')
            plt.tight_layout()
            plt.savefig(os.path.join(img_out, 'thermal_stress_stress_contour.png'), dpi=150, bbox_inches='tight')
            plt.close()
            print('  Saved thermal_stress_stress_contour.png')


def plot_adaptive_case(outdir_base, image_dir):
    adapt_dir = os.path.join(outdir_base, 'plate_hole', 'simulations', 'adapt')
    mesh_path = os.path.join(adapt_dir, 'mesh.json')
    conv_path = os.path.join(adapt_dir, 'adaptive_convergence.json')
    if not (os.path.exists(mesh_path) and os.path.exists(conv_path)):
        print('Skipping adaptive plate_hole: missing outputs')
        return

    print('\nProcessing adaptive plate_hole:')
    img_out = os.path.join(image_dir, 'plate_hole', 'simulations')
    os.makedirs(img_out, exist_ok=True)

    mesh_data = _load_json(mesh_path)
    _, x, y, polys = _triangulate_mesh(mesh_data)
    fig, ax = plt.subplots(figsize=(6.5, 6.5))
    pc = PolyCollection(polys, facecolors='#eef4fa', edgecolors='#1f4e79', linewidths=0.5)
    ax.add_collection(pc)
    ax.autoscale()
    ax.set_aspect('equal')
    ax.set_xlabel('x (m)')
    ax.set_ylabel('y (m)')
    ax.set_title(f'Adaptive Mesh ({len(x)} nodes, {len(polys)} elements)')
    plt.tight_layout()
    plt.savefig(os.path.join(img_out, 'plate_hole_adaptive_mesh.png'), dpi=150, bbox_inches='tight')
    plt.close()
    print('  Saved plate_hole_adaptive_mesh.png')

    conv = _load_json(conv_path)
    u_nodes = [d['nodes'] for d in conv['uniform']]
    u_scf = [d['scf'] for d in conv['uniform']]
    a_nodes = [d['nodes'] for d in conv['adaptive']]
    a_scf = [d['scf'] for d in conv['adaptive']]

    fig, ax = plt.subplots(figsize=(7.5, 4.5))
    ax.plot(u_nodes, u_scf, 'b--s', lw=1.8, label='Uniform Refinement')
    ax.plot(a_nodes, a_scf, 'r-o', lw=2.0, label='ZZ Adaptive Refinement')
    ax.axhline(3.0, color='k', ls=':', lw=1.5, label='Kirsch Analytical (SCF = 3.0)')
    ax.set_xscale('log')
    ax.set_xlabel('Number of Nodes (log scale)')
    ax.set_ylabel('Stress Concentration Factor (SCF)')
    ax.set_title('Plate with Hole: Uniform vs Adaptive SCF')
    ax.grid(True, which='both', alpha=0.3)
    ax.legend()
    plt.tight_layout()
    plt.savefig(os.path.join(img_out, 'plate_hole_convergence.png'), dpi=150, bbox_inches='tight')
    plt.close()
    print('  Saved plate_hole_convergence.png')


def plot_advanced_cases(outdir_base, image_dir):
    # 1. Modal
    modal_dir = os.path.join(outdir_base, 'modal', 'simulations')
    if os.path.exists(os.path.join(modal_dir, 'modes.json')):
        print('\nProcessing modal:')
        img_out = os.path.join(image_dir, 'modal', 'simulations')
        os.makedirs(img_out, exist_ok=True)
        mesh_data = _load_json(os.path.join(modal_dir, 'mesh.json'))
        modes_data = _load_json(os.path.join(modal_dir, 'modes.json'))
        _, x, y, _ = _triangulate_mesh(mesh_data)
        freqs = modes_data['frequencies_hz']
        shapes = modes_data['mode_shapes']

        fig, axes = plt.subplots(3, 1, figsize=(8, 6.5), sharex=True)
        for m_idx in range(3):
            ax = axes[m_idx]
            phi = np.array(shapes[m_idx])
            ux = phi[0::2]
            uy = phi[1::2]
            xd = x + 0.12 * ux
            yd = y + 0.12 * uy
            for e in mesh_data['quad_elements']:
                ids = [e['n0'], e['n1'], e['n2'], e['n3'], e['n0']]
                ax.plot(x[ids], y[ids], color='#cccccc', lw=0.6)
                ax.plot(xd[ids], yd[ids], color='#1f4e79', lw=0.9)
            ax.set_aspect('equal')
            ax.set_ylabel('y (m)')
            ax.set_title(f'Mode {m_idx + 1}: f = {freqs[m_idx]:.2f} Hz')
        axes[-1].set_xlabel('x (m)')
        plt.tight_layout()
        plt.savefig(os.path.join(img_out, 'modal_modes.png'), dpi=150, bbox_inches='tight')
        plt.close()
        print('  Saved modal_modes.png')

    # 2. Nonlinear
    nl_dir = os.path.join(outdir_base, 'nonlinear', 'simulations')
    if os.path.exists(os.path.join(nl_dir, 'load_displacement.json')):
        print('\nProcessing nonlinear:')
        img_out = os.path.join(image_dir, 'nonlinear', 'simulations')
        os.makedirs(img_out, exist_ok=True)
        ld = _load_json(os.path.join(nl_dir, 'load_displacement.json'))
        fig, ax = plt.subplots(figsize=(7.5, 4.5))
        ax.plot([0] + ld['linear_uy'], [0] + ld['load_fraction'], 'b--s', lw=1.8, label='Linear Elastic')
        ax.plot([0] + ld['nonlinear_uy'], [0] + ld['load_fraction'], 'r-o', lw=2.0, label='Total Lagrangian (Nonlinear)')
        ax.set_xlabel('Tip Vertical Deflection |uy| (m)')
        ax.set_ylabel('Normalized Load (P / P_max)')
        ax.set_title('Large-Deflection Cantilever: Stress Stiffening Response')
        ax.grid(True, alpha=0.3)
        ax.legend()
        plt.tight_layout()
        plt.savefig(os.path.join(img_out, 'nonlinear_load_disp.png'), dpi=150, bbox_inches='tight')
        plt.close()
        print('  Saved nonlinear_load_disp.png')

        mesh_data = _load_json(os.path.join(nl_dir, 'mesh.json'))
        disp = _load_json(os.path.join(nl_dir, 'displacement.json'))['nodes']
        _, x, y, _ = _triangulate_mesh(mesh_data)
        ux = np.array([d['ux'] for d in disp])
        uy = np.array([d['uy'] for d in disp])
        xd, yd = x + ux, y + uy
        fig, ax = plt.subplots(figsize=(8, 4.5))
        for e in mesh_data['quad_elements']:
            ids = [e['n0'], e['n1'], e['n2'], e['n3'], e['n0']]
            ax.plot(x[ids], y[ids], color='#bbbbbb', lw=0.6)
            ax.plot(xd[ids], yd[ids], color='#c0392b', lw=1.0)
        ax.set_aspect('equal')
        ax.set_xlabel('x (m)')
        ax.set_ylabel('y (m)')
        ax.set_title('Total Lagrangian Deformed Configuration (1:1 True Scale)')
        plt.tight_layout()
        plt.savefig(os.path.join(img_out, 'nonlinear_deformed.png'), dpi=150, bbox_inches='tight')
        plt.close()
        print('  Saved nonlinear_deformed.png')

    # 3. Contact
    c_dir = os.path.join(outdir_base, 'contact', 'simulations')
    if os.path.exists(os.path.join(c_dir, 'stress.json')):
        print('\nProcessing contact:')
        img_out = os.path.join(image_dir, 'contact', 'simulations')
        os.makedirs(img_out, exist_ok=True)
        mesh_data = _load_json(os.path.join(c_dir, 'mesh.json'))
        stress = _load_json(os.path.join(c_dir, 'stress.json'))['elements']
        _, x, y, polys = _triangulate_mesh(mesh_data)
        vm = np.array([s['von_mises'] for s in stress]) / 1e6
        fig, ax = plt.subplots(figsize=(7.5, 4.5))
        pc = PolyCollection(polys, array=vm, cmap='turbo', edgecolors='#222222', linewidths=0.4)
        ax.add_collection(pc)
        ax.axhline(0.0, color='k', lw=2.0, label='Rigid Foundation (y = 0)')
        ax.autoscale()
        cbar = plt.colorbar(pc, ax=ax)
        cbar.set_label('Von Mises Stress (MPa)')
        ax.set_aspect('equal')
        ax.set_xlabel('x (m)')
        ax.set_ylabel('y (m)')
        ax.set_title('2D Elastic Block Contact - Von Mises Stress')
        ax.legend(loc='upper right')
        plt.tight_layout()
        plt.savefig(os.path.join(img_out, 'contact_stress_contour.png'), dpi=150, bbox_inches='tight')
        plt.close()
        print('  Saved contact_stress_contour.png')
