# CrucibleFEA: C++ 2D/3D Structural, Thermal, & Modal Finite Element Solver

[![C++20](https://img.shields.io/badge/C%2B%2B-20-blue.svg?logo=cplusplus&logoColor=white)](https://en.cppreference.com/w/cpp/20)
[![Platform](https://img.shields.io/badge/Platform-macOS%20%7C%20Linux-lightgrey.svg)]()
[![Tests](https://img.shields.io/badge/Tests-77-brightgreen.svg)]()
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

Interactive Technical Monograph and WebGL Viewer: [https://ajeet-krish.github.io/Crucible-FEA/](https://ajeet-krish.github.io/Crucible-FEA/)
Source Repository: [https://github.com/ajeet-krish/Crucible-FEA](https://github.com/ajeet-krish/Crucible-FEA)

## Abstract

CrucibleFEA is a first-principles C++20 finite element engine built to expose and verify every stage of computational solid mechanics and heat transfer: isoparametric 2D/3D element formulation, OpenCASCADE parametric CAD ingestion via Gmsh v4.1, sparse COO-to-CSR assembly, symmetric Dirichlet elimination, direct sparse `SimplicialLDLT` and OpenMP-parallelized Preconditioned Conjugate Gradient (PCG) solvers, coupled thermoelasticity, nonlinear Stefan-Boltzmann radiation, consistent-mass modal subspace iteration, Total Lagrangian finite strain, and active-set contact.

The project pairs six three-dimensional aerospace and robotics case studies with a 20-benchmark Verification and Validation (V&V) suite backed by 77 automated Google Tests. Every study in this repository and on the companion web monograph is documented using ASME V&V 10 / NASA-STD-7009 reporting practices: Stress Classification Lines (SCL), through-wall stress linearization, 2D cross-section slices, energy conservation checks, and analytical convergence plots.

## Contents

1. [3D Aerospace & Robotics Case Studies](#3d-aerospace--robotics-case-studies)
   - [1. 7075-T6 Aerospace Clevis Lug Bracket](#1-7075-t6-aerospace-clevis-lug-bracket)
   - [2. Inconel 718 Rocket Chamber Thermoelasticity](#2-inconel-718-rocket-chamber-thermoelasticity)
   - [3. Regeneratively Cooled Rocket Thrust Chamber](#3-regeneratively-cooled-rocket-thrust-chamber)
   - [4. Space Telescope Ti-6Al-4V Bipod Flexure](#4-space-telescope-ti-6al-4v-bipod-flexure)
   - [5. Robotics Actuator Housing](#5-robotics-actuator-housing)
   - [6. CubeSat Bimetallic Vacuum Radiator](#6-cubesat-bimetallic-vacuum-radiator)
2. [How CrucibleFEA Works & Verification Architecture](#how-cruciblefea-works--verification-architecture)
   - [Element Library & Shear Locking Mitigation](#element-library--shear-locking-mitigation)
   - [Sparse Assembly, Elimination & Solver Scaling](#sparse-assembly-elimination--solver-scaling)
   - [Thermal Conduction & Nonlinear Radiation](#thermal-conduction--nonlinear-radiation)
   - [Modal Dynamics, Geometric Nonlinearity & Contact](#modal-dynamics-geometric-nonlinearity--contact)
   - [Master Verification Scorecard](#master-verification-scorecard)
3. [Repository Structure](#repository-structure)
4. [Build & Execution](#build--execution)
5. [References & License](#references--license)

## 3D Aerospace & Robotics Case Studies

All six flagship studies use parametric OpenCASCADE CAD (`cad/*.geo` / `cad/*.step`) meshed with second-order 10-node curved tetrahedra (`T10`) in Gmsh v4.1, solved in C++20, and postprocessed into 300-DPI publication figures and VTK `.vtu` / WebGL datasets.

### 1. 7075-T6 Aerospace Clevis Lug Bracket

A structural attachment lug (Aluminum 7075-T6, $E = 71.7\text{ GPa}$, $S_y = 503\text{ MPa}$) clamped at the base flange and loaded over the upper 180-degree pin bore by a 15.0 kN distributed cosine bearing pressure integrated over curved `T6` surface triangles (2,888 nodes, 1,452 `T10` elements, 8,664 DOFs).

| Response Metric | CrucibleFEA Value | Engineering Basis |
| - | -: | - |
| Peak Von Mises Stress | 85.64 MPa | Symmetric transverse bore shoulders |
| Net Stress Concentration ($K_{tn}$) | 2.38 | Peak bore stress / nominal net-section tension |
| Yield Factor of Safety (FoS) | 5.87 | Relative to 7075-T6 $S_y = 503\text{ MPa}$ |

![Lug Bracket Von Mises Stress](docs/assets/images/lug_bracket/simulations/lug_bracket_stress.png)

![Pin Bore Circumferential Stress vs Cosine Bearing Pressure](docs/assets/images/pub/lug_bore_circumferential.png)

![Net-Section Ligament Stress Classification Line](docs/assets/images/pub/lug_ligament_scl.png)

### 2. Inconel 718 Rocket Chamber Thermoelasticity

Weakly coupled 3D steady-state thermal conduction and internal combustion pressure on an Inconel 718 cylindrical chamber section ($r_i = 50\text{ mm}$, $r_o = 62\text{ mm}$, $T_i = 900\text{ K}$, $T_o = 350\text{ K}$, $p_i = 20\text{ MPa}$; 3,647 nodes, 1,930 `T10` elements, 10,941 DOFs), validated directly against the closed-form Lame pressure and Timoshenko-Goodier thermoelastic solutions.

| Verification Quantity | Measured Result | Analytical Basis |
| - | -: | - |
| Max Radial Temperature Error | 0.037% | Exact logarithmic wall conduction $T(r)$ |
| Hoop Stress $L_2$ Error | 0.58% | Lame + Timoshenko-Goodier superposition |
| Peak Von Mises Stress | 1,389.5 MPa | Inner hot-wall compressive hoop state |

![Nozzle Thermoelastic 3-Panel Validation](docs/assets/images/pub/nozzle_validation_3panel.png)

![Nozzle Through-Wall ASME Stress Linearization](docs/assets/images/pub/nozzle_stress_linearization.png)

### 3. Regeneratively Cooled Rocket Thrust Chamber

A bimetallic 90-degree periodic sector combining a high-conductivity CuCrZr inner liner ($k = 320\text{ W/(m K)}$) with an Inconel 718 structural closeout jacket ($k = 11.4\text{ W/(m K)}$) and six internal cryogenic cooling channels (10,302 nodes, 5,709 `T10` elements, 30,906 DOFs). Robin convection is integrated on both the hot-gas wall ($h_g = 12\text{ kW/(m}^2\text{ K)}$, $T_{\text{aw}} = 2,600\text{ K}$) and the coolant channels ($h_c = 65\text{ kW/(m}^2\text{ K)}$, $T_c = 120\text{ K}$), coupled with 10 MPa chamber pressure and 15 MPa coolant pressure.

| Engineering KPI | CrucibleFEA Value | Physical Interpretation |
| - | -: | - |
| Hot-Gas Heat Input / Balance Error | 36.12 kW / 4.0e-14% | Exact global convective energy conservation |
| Peak Liner / Jacket Temperature | 751.6 K / 521.5 K | CuCrZr liner safely below softening limit |
| CuCrZr Liner Peak Von Mises | 849.0 MPa | Hot-gas rib thermal compression (LCF zone) |
| Inconel 718 Jacket Peak / FoS | 817.4 MPa / 1.27 | Closeout jacket remains elastic ($S_y = 1,035\text{ MPa}$) |

![Regen Chamber Mid-Plane Thermal and Von Mises Cross Section](docs/assets/images/pub/regen_cross_section.png)

![Regen Chamber Radial Rib vs Channel Paths](docs/assets/images/pub/regen_radial_paths.png)

![Regen Chamber Margin and Energy Balance](docs/assets/images/pub/regen_margin_balance.png)

### 4. Space Telescope Ti-6Al-4V Bipod Flexure

A three-blade kinematic optical mount (Ti-6Al-4V Grade 5, $E = 113.8\text{ GPa}$, $S_y = 880\text{ MPa}$; 12,892 nodes, 6,175 `T10` elements, 38,676 DOFs) evaluated across three qualification regimes: 15g axial + 6g lateral launch inertia with a 2.5 kg payload, 3D consistent-mass modal subspace iteration (27-point Duffy quadrature), and +60 K aluminum spacecraft bus thermal soak isolation.

| Qualification Metric | CrucibleFEA Value | Engineering Basis |
| - | -: | - |
| Launch Peak Stress / FoS | 8.25 MPa / 106.7 | 15g axial + 6g lateral + 2.5 kg star tracker |
| Modes 1 & 2 (Lateral Bending) | 1,709.9 / 1,710.4 Hz | Degenerate symmetric pair (>17x above 100 Hz cutoff) |
| Thermal Bus Isolation Stress | 167.7 MPa | +60 K Al 6061 bus CTE mismatch (FoS 5.25) |
| Optical Piston / Pointing Tilt | -12.09 um / 0.82 urad | Least-squares plane fit over top mirror pads |

![Bipod Flexure 6-Mode Natural Frequency Spectrum](docs/assets/images/pub/bipod_modal_spectrum.png)

![Bipod Flexure Multi-Load-Case Stress Envelope](docs/assets/images/pub/bipod_loadcase_comparison.png)

![Bipod Flexure Optical Pad Vertical Deflection Map](docs/assets/images/pub/bipod_optical_pad_map.png)

### 5. Robotics Actuator Housing

A weight-relieved 7075-T6 harmonic-drive actuator housing (30,019 nodes, 16,046 `T10` elements, 90,057 DOFs) analyzed under coupled 85 W stator heat dissipation (finned natural convection + mounting-flange heat sink), 4.5 kN cosine radial bearing shock load, and 120 N m reaction torque shear traction.

| Engineering KPI | CrucibleFEA Value | Design Check |
| - | -: | - |
| Housing Operating Temperature | 74.2 C to 77.0 C | Safe margin below 105 C magnet derating |
| Peak Von Mises Stress / FoS | 196.3 MPa / 2.56 | Combined shock, torque, and thermal strain |
| Bearing-Bore Ovalization | 88.07 um | Peak-to-valley diametral distortion at $r = 26\text{ mm}$ |

![Actuator Bearing Bore Radial Ovalization Polar Plot](docs/assets/images/pub/actuator_bore_ovalization.png)

![Actuator Mid-Plane Thermal and Stress Cross Section](docs/assets/images/pub/actuator_cross_section.png)

### 6. CubeSat Bimetallic Vacuum Radiator

A 2U spacecraft avionics radiator combining an Al 6061-T6 chassis with an embedded C11000 Copper heat spreader (24,641 nodes, 13,367 `T10` elements, 73,923 DOFs), dissipating 19 W from RF PA, OBC, and Reaction Wheel pads strictly via nonlinear Stefan-Boltzmann radiation ($\varepsilon = 0.88$, $T_{\text{space}} = 4\text{ K}$).

| Engineering KPI | CrucibleFEA Value | Verification Check |
| - | -: | - |
| Newton-Raphson Radiation | 4 iterations | Converged to 1.5e-10% global heat balance error |
| RF / OBC / RW Pad Temps | 41.1 C / 40.8 C / 40.4 C | Safely below 60 C operational / 85 C junction limits |
| Al 6061-T6 / Cu C110 Peak Stress | 196.5 MPa (FoS 1.40) / 66.7 MPa (FoS 3.30) | Bimetallic CTE mismatch under fixed mounts |

![CubeSat Thermal Qualification and CTE-Mismatch Margins](docs/assets/images/pub/cubesat_thermal_budget.png)

![CubeSat Bimetallic Surface Temperature and Interface Stress](docs/assets/images/pub/cubesat_bimetallic_slice.png)

## How CrucibleFEA Works & Verification Architecture

Each solver subsystem is built in header-only C++20 modules under `src/` and verified against analytical benchmarks before being applied to 3D CAD assemblies.

### Element Library & Shear Locking Mitigation

`elements.hpp` and `elements_3d.hpp` implement isoparametric shape functions, Jacobian mapping with negative-Jacobian guards, and Gauss quadrature across 2D (`Bar2`, `T3`, `Q4` Full/SRI/B-Bar, `Q8` serendipity) and 3D (`T4`, `H8` trilinear hexahedron, `T10` quadratic tetrahedron) elements.

- **Patch & Truss Verification**: Constant-strain `Q4`, `Q8`, and `T10` patch tests recover exact uniform stress to machine precision (0.00% error), while the 3-bar Michell truss matches exact analytical nodal displacements.
- **Shear Locking & Adaptivity Benchmarks**: Full-integration `Q4` exhibits parasitic shear locking in thin bending (`Cantilever` and `Cook's Membrane`). Switching to 8-node `Q8` serendipity (`3x3` Gauss) eliminates locking, converging to 0.139 mm tip deflection (`< 1%` error) and 13.68 mm on Cook's membrane. On `Plate with Hole`, Zienkiewicz-Zhu Superconvergent Patch Recovery (SPR) drives red-green adaptive h-refinement toward the exact Kirsch stress concentration factor $K_t = 3.00$.

![Cantilever and Cook Q4 vs Q8 Convergence](docs/assets/images/pub/bending_convergence_loglog.png)

![Plate with Hole Adaptive SCF Convergence](docs/assets/images/pub/plate_hole_scf_dofs.png)

### Sparse Assembly, Elimination & Solver Scaling

Global matrices are accumulated in COO triplet form (`sparse.hpp`), compressed into CSR with OpenMP-parallelized sparse matrix-vector products (`CSRMatrix::operator*`), and constrained via **symmetric row-and-column Dirichlet elimination** (`fea::apply_dirichlet_elimination`). Preserving exact symmetry and positive definiteness allows direct `Eigen::SimplicialLDLT` factorization alongside OpenMP Jacobi-preconditioned Conjugate Gradient (`PCG`).

On 3D `H8` scaling benchmarks from 396 DOFs up to 12,177 DOFs, OpenMP Jacobi-PCG scales nearly linearly with problem size and achieves a **4.8x speedup** over direct `SimplicialLDLT` at 12,177 DOFs (270 ms vs. 1,302 ms).

![3D Solver Complexity Scaling and Speedup](docs/assets/images/pub/scaling_loglog_speedup.png)

### Thermal Conduction & Nonlinear Radiation

`thermal.hpp` and `thermal_3d.hpp` assemble Fourier conductivity matrices, volumetric heat sources, Robin convection boundaries, and exact Stefan-Boltzmann $T^4$ radiation surface tangent matrices for damped Newton-Raphson solving, feeding consistent nodal thermal load vectors into linear elasticity.

The 2D thermal V&V suite verifies six closed-form benchmarks: 1D linear conduction (exact), annular logarithmic conduction (`< 1%`), 2D Fourier heat generation (`< 2%`), convective cooling fin $\cosh$ profile (`< 3%`), multi-material flux continuity (`< 1%`), and thermoelastic bending.

![Thermal V&V Suite Analytical Centerlines](docs/assets/images/pub/thermal_suite_centerlines.png)

### Modal Dynamics, Geometric Nonlinearity & Contact

- **Modal Subspace Iteration (`dynamics.hpp`)**: Eliminates Dirichlet DOFs before constructing consistent `Q4` or 27-point Duffy `T10` mass matrices, extracting natural frequencies via M-orthonormalized subspace iteration and Jacobi Rayleigh-Ritz projection. Cantilever bending modes 1 to 3 match Euler-Bernoulli theory within `1.24% / 0.58% / 0.28%`.
- **Total Lagrangian Nonlinearity (`nonlinear.hpp`)**: Uses Green-Lagrange finite strain and Second Piola-Kirchhoff stress with incremental Newton-Raphson tangent stiffness ($\mathbf{K}_T = \mathbf{K}_{\text{mat}} + \mathbf{K}_\sigma$), converging to a `1.47e-7` residual and capturing `-27.0 mm` axial foreshortening on a large-deflection cantilever.
- **Frictionless Contact (`contact.hpp`)**: Enforces Signorini non-penetration via an active-set normal penalty algorithm, stabilizing on an 11-node contact patch in 5 iterations with `1.5e-12%` global equilibrium error and `6.55e-8 m` max penetration.

![Modal Centerline Shapes and Frequency Error](docs/assets/images/pub/modal_shapes_validation.png)

![Total Lagrangian Load-Deflection and Foreshortening](docs/assets/images/pub/nonlinear_validation.png)

![Contact Interface Stress and Normal Displacement](docs/assets/images/pub/contact_interface_profile.png)

### Master Verification Scorecard

![CrucibleFEA Master Verification Accuracy Scorecard](docs/assets/images/pub/vv_master_scorecard.png)

## Repository Structure

```text
Crucible-FEA/
├── src/                        # Header-only C++20 FEA library, solvers & benchmark mains
│   ├── fea.hpp                 # Unified solver include & SolverConfig
│   ├── elements.hpp            # Bar2, T3, Q4 (Full/SRI/B-Bar), Q8 elements
│   ├── elements_3d.hpp         # T4, H8, and quadratic T10 elements
│   ├── sparse.hpp              # COO -> CSR sparse matrix with OpenMP SpMV
│   ├── solver.hpp              # Cholesky, Eigen SimplicialLDLT, Jacobi/SSOR/IC(0) PCG
│   ├── thermal.hpp / _3d.hpp   # Steady conduction, Robin BC, T^4 radiation, thermoelasticity
│   ├── loads_3d.hpp            # T6/T3 surface pressure, traction & body forces
│   ├── gmsh_io.hpp             # Gmsh .msh v4.1 ASCII importer with physical groups
│   ├── dynamics.hpp            # Consistent mass, Newmark-beta, subspace modal solver
│   ├── nonlinear.hpp           # Total Lagrangian Newton-Raphson solver
│   ├── contact.hpp             # Active-set penalty contact solver
│   └── vtk_export.hpp          # ParaView .vtu XML writer
├── cad/                        # Parametric OpenCASCADE .geo / .step models
├── tests/                      # 77 Google Test unit and V&V cases
├── scripts/
│   ├── generate_publication_plots.py  # 300-DPI ASME/NASA Matplotlib figure generator
│   ├── export_web_data.py      # Solver output -> WebGL JSON & benchmarks.json
│   └── postprocess.py          # Per-case contour & convergence plotting
├── web/                        # Vite + React + TypeScript + Three.js monograph source
└── docs/                       # Compiled static monograph deployed to GitHub Pages
```

## Build & Execution

### Prerequisites

- C++20 compiler (Clang 14+ on macOS, GCC 12+ on Linux)
- CMake 3.20+, OpenMP, Eigen3 (for `SimplicialLDLT`), Gmsh 4+ (for 3D `.geo` meshing)
- Python 3.9+ with NumPy and Matplotlib (for publication plots)
- Node.js 20+ (only if rebuilding the `web/` frontend)

### Build & Run Tests

```bash
cmake -B build && cmake --build build -j$(nproc)
./build/FEA_Tests
```

### Run 3D Aerospace & Robotics Studies

```bash
./build/FEA_LugBracket
./build/FEA_NozzleThermoelastic
./build/FEA_RegenChamber
./build/FEA_BipodFlexure
./build/FEA_ActuatorHousing
./build/FEA_CubeSatRadiator
```

### Unified CLI & Web Monograph

```bash
./build/crucible list
./build/crucible bench cantilever --solver eigen --bc elim --vtk --out output/cli_cantilever

# Regenerate static publication plots and web datasets
python3 scripts/export_web_data.py
python3 scripts/generate_publication_plots.py

# Preview the technical monograph locally
python3 -m http.server -d docs 8765
```

## References & License

1. Cook, R.D., Malkus, D.S., Plesha, M.E., and Witt, R.J., *Concepts and Applications of Finite Element Analysis*, 4th ed., Wiley, 2001.
2. Hughes, T.J.R., *The Finite Element Method: Linear Static and Dynamic Finite Element Analysis*, Dover, 2000.
3. Zienkiewicz, O.C., Taylor, R.L., and Zhu, J.Z., *The Finite Element Method: Its Basis and Fundamentals*, 7th ed., Butterworth-Heinemann, 2013.
4. Bathe, K.J., *Finite Element Procedures*, 2nd ed., Watertown, MA, 2014.
5. ASME V&V 10, *Guide for Verification and Validation in Computational Solid Mechanics*, American Society of Mechanical Engineers.

Licensed under the MIT License. See [LICENSE](LICENSE) for details.
