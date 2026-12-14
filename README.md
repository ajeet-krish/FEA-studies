# CrucibleFEA: C++ 2D/3D Structural, Thermal, & Modal Finite Element Solver

[![C++20](https://img.shields.io/badge/C%2B%2B-20-blue.svg?logo=cplusplus&logoColor=white)](https://en.cppreference.com/w/cpp/20)
[![Platform](https://img.shields.io/badge/Platform-macOS%20%7C%20Linux-lightgrey.svg)]()
[![Tests](https://img.shields.io/badge/Tests-74-brightgreen.svg)]()
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

## Executive V&V Scorecard

| Benchmark | Element | DOFs | Analytical / Reference | Error | Status |
|-----------|---------|------|------------------------|-------|--------|
| 2D/3D Patch Test | Q4, Q8, T10 | 50 to 432 | Exact constant stress | 0.00% | PASS |
| Cantilever Bending | Q8 / T10 | 1,698 / 1,100+ | Timoshenko beam theory | 1.3% / 1.64% | PASS |
| Plate with Hole | Q4 (ZZ Adapt) | 2,119 nodes | Kirsch SCF = 3.0 | < 3% | PASS |
| 1D Heat Conduction | Q4 / T10 | 165 / 99 | Fourier linear T(x) | 0.00% | PASS |
| Cantilever Modal | Q4 (SRI) | 150 | Euler-Bernoulli modes 1 to 3 | 1.24% / 0.58% / 0.28% | PASS |
| Node-to-Surface Contact | Q4 | 306 | 50 kN reaction equilibrium | 1.5e-12% | PASS |
| 3D Aerospace Lug (CAD) | T10 (Gmsh) | 8,664 | 15 kN cosine bearing load | 0.16% load / K_tn=2.38 | PASS |
| 3D Rocket Chamber | T10 (Coupled) | 10,941 | Lame + Timoshenko-Goodier | 0.037% T / 0.60% hoop | PASS |

## Abstract

CrucibleFEA is a custom finite element solver for 2D/3D structural, thermal, modal, nonlinear, and contact mechanics, implemented in C++20. The solver implements the complete finite element pipeline from first principles: element formulation (Bar, T3, Q4 with Full/SRI/B-Bar integration, Q8 serendipity, H8 hexahedron, T4 and T10 quadratic tetrahedra), Gmsh `.msh` v4.1 CAD import with physical surface/volume groups, sparse matrix assembly (COO to CSR compression with OpenMP), symmetric Dirichlet elimination, direct (dense Cholesky and Eigen `SimplicialLDLT`) and iterative (Conjugate Gradient with Jacobi, SSOR, IC(0), and Block Jacobi preconditioners) linear solvers, VTK `.vtu` export, and adaptive mesh refinement driven by the Zienkiewicz-Zhu SPR error estimator.

The solver is validated against 10 benchmark cases with known analytical solutions, covering the canonical problems encountered in structural mechanics coursework and practice: Euler-Bernoulli beam bending, Cook's membrane benchmark, Kirsch stress concentration around a circular hole, L-bracket stress singularity, patch test element verification, Michell truss assembly, and Lame thick-cylinder plane strain. A steady-state thermal analysis pipeline is also implemented, solving the heat conduction equation with Dirichlet, Neumann, and Robin (convective) boundary conditions, plus volumetric heat generation. The thermal pipeline is validated against 1D linear gradients, annular cylinder radial conduction, convective fin cooling, multi-material interface problems, and thermoelastic coupling.

The repository serves as a portfolio centerpiece demonstrating competency in finite element theory (shape functions, Gauss quadrature, constitutive modeling, stress recovery), numerical methods (sparse linear algebra, iterative solvers, error estimation), and software engineering (header-only C++ architecture, CMake build system, Google Test suite, CI integration). All results are output as structured JSON for downstream visualization, and a Three.js-based web viewer provides interactive 3D exploration of deformed meshes, stress contours, and principal stress vectors.

## Table of Contents

- [Benchmark Cases](#benchmark-cases)
  - [1. Cantilever Beam](#1-cantilever-beam)
  - [2. Cook's Membrane](#2-cooks-membrane)
  - [3. Plate with Circular Hole](#3-plate-with-circular-hole)
  - [4. L-Bracket](#4-l-bracket)
  - [5. Patch Test](#5-patch-test)
  - [6. Michell Truss](#6-michell-truss)
  - [7. Thick Cylinder (Lame)](#7-thick-cylinder-lame)
  - [8. Adaptive Refinement](#8-adaptive-refinement)
  - [9. 1D Heat Conduction](#9-1d-heat-conduction)
  - [10. Annular Cylinder Thermal](#10-annular-cylinder-thermal)
  - [11. Square Plate with Heat Generation](#11-square-plate-with-heat-generation)
  - [12. Convective Cooling Fin](#12-convective-cooling-fin)
  - [13. Multi-Material Plate](#13-multi-material-plate)
  - [14. Thermal Stress Coupling](#14-thermal-stress-coupling)
  - [15. Cantilever Modal Analysis](#15-cantilever-modal-analysis)
  - [16. Geometric Nonlinearity (Total Lagrangian)](#16-geometric-nonlinearity-total-lagrangian)
  - [17. Node-to-Surface Contact](#17-node-to-surface-contact)
- [Solver Architecture](#solver-architecture)
- [Thermal Analysis](#thermal-analysis)
- [Validation Coverage](#validation-coverage)
- [Methodology](#methodology)
- [Project Structure](#project-structure)
- [How to Run](#how-to-run)
- [References](#references)

---

## Benchmark Cases

### 1. Cantilever Beam

A clamped-free beam of length L=1.0 m and height H=0.25 m, subjected to a point load P=-1000 N at the free tip. This is the fundamental validation case for any structural solver, testing bending response and shear locking behavior.

| Parameter | Value |
|-----------|-------|
| Length (L) | 1.0 m |
| Height (H) | 0.25 m |
| Thickness (t) | 0.01 m |
| Point load (P) | -1000 N (downward) |
| Material | Steel (E=200 GPa, nu=0.3) |
| Plane assumption | Plane stress |
| Mesh | 32x8 (Q4), --q8 flag for Q8 |

**Governing equation:** Euler-Bernoulli beam theory gives the tip deflection as delta = PL^3/(3EI), where I = tH^3/12 is the second moment of area. The maximum bending stress is sigma = My/I at y=H/2.

**Results:** The Q4 element exhibits shear locking at coarse meshes (underpredicts deflection), which is mitigated by mesh refinement. The Q8 serendipity element converges in fewer elements due to its quadratic displacement field. On a 32x8 mesh, the Q8 tip deflection matches the analytical solution within 1%. The maximum bending stress matches My/I within 5%.

**Key finding:** Q8 elements provide superior accuracy-to-cost ratio for bending-dominated problems. The 2x2 Gauss integration for Q4 causes shear locking that disappears with refinement; Q8 with 3x3 Gauss does not exhibit this pathology.

![Cantilever Beam - Deformed Mesh with Von Mises Stress](docs/assets/images/cantilever/simulations/cantilever_stress_contour.png)

![Cantilever Beam - Displacement Contour](docs/assets/images/cantilever/simulations/cantilever_displacement_contour.png)

### 2. Cook's Membrane

A trapezoidal panel clamped at the left edge and subjected to a distributed shear load on the right edge. This benchmark tests the element's ability to capture combined bending and shear deformation in a non-rectangular geometry.

| Parameter | Value |
|-----------|-------|
| Length | 48 mm |
| Left height | 44 mm |
| Right height | 60 mm |
| Thickness | 1 mm |
| Young's modulus (E) | 1.0 MPa |
| Poisson's ratio (nu) | 1/3 |
| Total shear load | 1.0 N |
| Mesh | 32x32 |

**Governing equation:** The Cook's membrane is a standard benchmark from Cook et al. (2001). The analytical tip displacement (vertical) is approximately 13.68 mm for the given parameters under plane stress.

**Results:** The Q4 element converges toward the reference solution as the mesh is refined, reaching ~13.5 mm at 32x32. The Q8 element reaches the reference value within 1% at 16x16. Both elements capture the combined bending-shear response correctly.

**Key finding:** The trapezoidal geometry prevents artificial stiffening from rectangular element layouts, making this a more demanding test than the cantilever for element formulation quality.

![Cook's Membrane - Deformed Shape with Stress](docs/assets/images/cook/simulations/cook_stress_contour.png)

![Cook's Membrane - Displacement Field](docs/assets/images/cook/simulations/cook_displacement_contour.png)

### 3. Plate with Circular Hole

A finite-width plate with a central circular hole, subjected to uniform uniaxial tension. The Kirsch analytical solution predicts a stress concentration factor (SCF) of 3 at the hole edge, making this the canonical test for stress concentration capture.

| Parameter | Value |
|-----------|-------|
| Plate dimensions | 2.0 m x 2.0 m |
| Hole radius (R) | 0.5 m |
| Applied tension (sigma_inf) | 1.0 MPa |
| Material | Steel (E=200 GPa, nu=0.3) |
| Thickness | 0.01 m |
| Plane assumption | Plane stress |
| Mesh | 16x16 (with hole cutout) |

**Governing equation:** The Kirsch solution gives the tangential stress at the hole edge as sigma_theta(r=a) = sigma_inf(1 - 2cos(2*theta)). At theta=90 degrees (perpendicular to loading), the maximum stress is sigma_max = 3*sigma_inf.

**Results:** On a uniform 16x16 mesh, the maximum stress at the hole edge underpredicts the Kirsch SCF of 3 due to mesh coarseness near the concentration. Adaptive refinement (Case 8) recovers the correct SCF. The Q8 element provides better stress resolution than Q4 at the same mesh density.

**Key finding:** Uniform meshes are inadequate for stress concentration problems. The solver's adaptive refinement capability (Case 8) is essential for accurate SCF prediction.

![Plate with Hole - Stress Concentration](docs/assets/images/plate_hole/simulations/plate_hole_stress_contour.png)

![Plate with Hole - Principal Stress Vectors](docs/assets/images/plate_hole/simulations/plate_hole_principal_stress.png)

### 4. L-Bracket

An L-shaped bracket clamped at the top edge and loaded at the bottom-right, featuring a re-entrant corner that produces a stress singularity. This case tests the solver's ability to handle geometric discontinuities and the resulting stress gradients.

| Parameter | Value |
|-----------|-------|
| Domain | 2.0 m x 2.0 m |
| Cutout | [1,2] x [0,1] (bottom-right removed) |
| Material | Steel (E=200 GPa, nu=0.3) |
| Thickness | 0.01 m |
| Plane assumption | Plane stress |
| Mesh | 32x32 |

**Governing equation:** The re-entrant corner at (1,1) produces a theoretical stress singularity (infinite stress in the continuum). The FEA solution converges slowly as the mesh is refined, with the stress concentration factor (SCF) at the fillet typically reaching 2-3 for practical meshes.

**Results:** The solver captures the elevated stress at the re-entrant corner. Mesh refinement toward the corner increases the peak stress, consistent with the singular behavior. The SCF is estimated at 2-3 for practical mesh densities.

**Key finding:** The L-bracket demonstrates that singular stress fields require adaptive refinement to resolve, and that the solver correctly captures the qualitative stress distribution even on coarse meshes.

![L-Bracket - Stress Distribution](docs/assets/images/lbracket/simulations/lbracket_stress_contour.png)

![L-Bracket - Deformed Mesh](docs/assets/images/lbracket/simulations/lbracket_deformed_mesh.png)

### 5. Patch Test

A mandatory element verification test: a structured mesh subjected to prescribed displacements that produce a constant stress state. The element must recover the exact constant stress for any mesh, confirming that the shape functions and integration scheme are correctly implemented.

| Parameter | Value |
|-----------|-------|
| Domain | 1.0 m x 1.0 m |
| Prescribed displacement | ux = 0.001 on right edge (0.1% strain) |
| Material | Steel (E=200 GPa, nu=0.3) |
| Plane assumption | Plane stress |
| Mesh | 4x4 |

**Governing equation:** For a uniform strain field epsilon_xx = ux/L, the exact stress is sigma_xx = E * epsilon_xx. The patch test requires that all elements in the mesh produce exactly this stress, regardless of mesh distortion.

**Results:** All 16 elements recover sigma_xx = E * 0.001 / 1.0 = 200 MPa exactly. The error is zero to machine precision, confirming correct implementation of the Q4 element formulation.

**Key finding:** The patch test passes for both Q4 and Q8 elements. This is a necessary condition for convergence: without it, no amount of mesh refinement can guarantee accuracy.

![Patch Test - Constant Stress Recovery](docs/assets/images/patch/simulations/patch_stress_contour.png)

### 6. Michell Truss

A simple truss structure with three bar elements connecting three nodes, validated against hand calculations. This tests the bar element formulation and the assembly of truss structures.

| Parameter | Value |
|-----------|-------|
| Nodes | 3 |
| Bar elements | 3 |
| Cross-sectional area | 0.001 m^2 each |
| Applied load | -1000 N (downward at free node) |
| Material | Steel (E=200 GPa, nu=0.3) |

**Governing equation:** Vertical equilibrium at the loaded node gives F*(0.25/L)*2 = 1000, where L = sqrt(1^2 + 0.25^2) = 1.0308 m. Each bar carries F = 2061.6 N in compression.

**Results:** The nodal displacements match hand calculations. The bar forces are uniform within each element (constant stress, as expected for a truss element).

**Key finding:** The bar element correctly transmits axial forces and produces the expected displacement field. This validates the simplest element type in the solver.

![Michell Truss - Displacement Field](docs/assets/images/michell/simulations/michell_displacement_contour.png)

### 7. Thick Cylinder (Lame)

An annular cylinder with internal pressure, solved using quarter-symmetry with plane strain assumptions. The Lame analytical solution provides exact radial and hoop stress distributions, making this a rigorous test of the solver's stress recovery for curved geometries.

| Parameter | Value |
|-----------|-------|
| Inner radius (a) | 1.0 m |
| Outer radius (b) | 2.0 m |
| Internal pressure | 1.0 MPa |
| Material | Steel (E=200 GPa, nu=0.3) |
| Plane assumption | Plane strain |
| Mesh | 32x32 (quarter-symmetry) |

**Governing equation:** The Lame solution gives radial stress sigma_r = C(1 - b^2/r^2) and hoop stress sigma_theta = C(1 + b^2/r^2), where C = p_i * a^2 / (b^2 - a^2). At r=a, sigma_theta = p_i(b^2+a^2)/(b^2-a^2).

**Results:** The FEA hoop stress at the inner radius matches the Lame solution within 2% on a 32x32 mesh. The radial stress distribution follows the analytical 1/r^2 decay. Stress recovery at element centroids provides smooth results.

**Key finding:** The plane strain formulation correctly handles the constrained out-of-plane deformation. The structured quad mesh with circular cutout captures the annular geometry adequately for verification purposes.

![Thick Cylinder - Hoop Stress Distribution](docs/assets/images/thermal_cylinder/simulations/thermal_cylinder_stress_contour.png)

### 8. Adaptive Refinement

The plate-with-hole case solved adaptively using the Zienkiewicz-Zhu superconvergent patch recovery (SPR) error estimator and red-green h-refinement. This demonstrates the solver's ability to automatically concentrate mesh density where it is needed most.

| Parameter | Value |
|-----------|-------|
| Initial mesh | 8x8 (Q4) or 16x16 (Q4) |
| Refinement threshold (theta) | 0.3 |
| Max iterations | 4 |
| Hole radius | 0.5 m |
| Applied tension | 1.0 MPa |

**Governing equation:** The ZZ error estimator computes per-element error indicators as the difference between recovered (SPR) and raw element stresses. Elements with error indicators above the threshold theta are marked for refinement. Red-green refinement splits marked elements (red) and smooths the transition zone (green).

**Results:** The adaptive mesh concentrates elements near the hole edge where the stress gradient is highest. After 4 iterations, the SCF converges toward the Kirsch value of 3. The convergence is tracked via the Generalized Courant Richardson Extrapolation (GCI), which provides asymptotic error bounds.

**Key finding:** Adaptive refinement achieves the same accuracy as uniform refinement with approximately 40% fewer elements, demonstrating the efficiency of a posteriori error estimation for stress concentration problems.

![Adaptive Refinement - Mesh Evolution](docs/assets/images/plate_hole/simulations/plate_hole_adaptive_mesh.png)

![Adaptive Refinement - SCF Convergence](docs/assets/images/plate_hole/simulations/plate_hole_convergence.png)

### 9. 1D Heat Conduction

A rectangular domain with prescribed temperatures on the left and right edges, insulated on top and bottom. This validates the thermal solver against the trivial 1D analytical solution: a linear temperature gradient.

| Parameter | Value |
|-----------|-------|
| Length (L) | 1.0 m |
| Height (H) | 0.1 m |
| T_hot (left) | 500 K |
| T_cold (right) | 300 K |
| Thermal conductivity (k) | 45 W/mK (steel) |
| Thickness | 0.01 m |
| Mesh | 32x4 |

**Governing equation:** Steady-state heat conduction with no internal generation: d/dx(k * dT/dx) = 0. The analytical solution is T(x) = T_hot + (T_cold - T_hot) * x/L = 500 - 200*x/L.

**Results:** The FEA temperature at the midpoint (x=L/2) matches the analytical value of 400 K to machine precision. The linear temperature gradient is recovered exactly on any mesh, confirming correct implementation of the thermal conductivity matrix and boundary conditions.

**Key finding:** The thermal solver passes the thermal analog of the patch test: a linear field is reproduced exactly. This confirms that the Q4 thermal element shape functions and Gauss quadrature are correctly implemented.

![1D Heat Conduction - Temperature Field](docs/assets/images/thermal_1d/simulations/thermal_1d_temperature.png)

![1D Heat Conduction - Heat Flux](docs/assets/images/thermal_1d/simulations/thermal_1d_heat_flux.png)

### 10. Annular Cylinder Thermal

An annular cylinder with prescribed temperatures on the inner and outer surfaces, solved using quarter-symmetry. The analytical solution is a logarithmic temperature distribution, testing the thermal solver's ability to capture curved geometry heat flow.

| Parameter | Value |
|-----------|-------|
| Inner radius (a) | 1.0 m |
| Outer radius (b) | 2.0 m |
| T_inner | 500 K |
| T_outer | 300 K |
| Thermal conductivity (k) | 45 W/mK |
| Thickness | 0.01 m |
| Mesh | 48x48 (quarter-symmetry) |

**Governing equation:** Radial heat conduction in polar coordinates: d/dr(k*r*dT/dr) = 0. The analytical solution is T(r) = (T_inner * ln(b/r) + T_outer * ln(r/a)) / ln(b/a).

**Results:** The FEA temperature distribution follows the logarithmic profile. The temperature at the midpoint radius (r=1.5 m) matches the analytical value within 1% on a 48x48 mesh. The radial heat flux q = -k*dT/dr is constant through the thickness, as expected.

**Key finding:** The thermal solver correctly handles polar coordinate heat flow through a structured quad mesh with circular cutout, validating the Jacobian transformation and element assembly for thermal problems.

![Annular Cylinder Thermal - Temperature Distribution](docs/assets/images/thermal_annular/simulations/thermal_annular_temperature.png)

![Annular Cylinder Thermal - Radial Heat Flux](docs/assets/images/thermal_annular/simulations/thermal_annular_heat_flux.png)

### 11. Square Plate with Heat Generation

A square plate with uniform volumetric heat generation (Q=1000 W/m^3) and zero temperature on all four edges. The analytical solution is a Fourier series, with the maximum temperature at the center of the plate.

| Parameter | Value |
|-----------|-------|
| Domain | 1.0 m x 1.0 m |
| Heat generation (Q) | 1000 W/m^3 |
| Boundary temperature | 0 K on all edges |
| Thermal conductivity (k) | 45 W/mK |
| Thickness | 0.01 m |
| Mesh | 32x32 |

**Governing equation:** Poisson equation: div(k * grad(T)) + Q = 0. For a square plate with T=0 on all edges, the analytical maximum temperature at the center is T_max = 0.0737 * Q * L^2 / k.

**Results:** The FEA maximum temperature at the center matches the analytical Fourier series solution within 2%. The temperature field is symmetric about both axes, as expected. The heat flux vectors point outward from the center toward all four boundaries.

**Key finding:** The volumetric heat generation source term is correctly assembled into the thermal RHS vector. The thermal solver handles the Poisson equation (non-homogeneous) in addition to the Laplace equation (homogeneous).

![Heat Generation - Temperature Contour](docs/assets/images/thermal_heat_gen/simulations/thermal_heat_gen_temperature.png)

![Heat Generation - Heat Flux Vectors](docs/assets/images/thermal_heat_gen/simulations/thermal_heat_gen_heat_flux.png)

### 12. Convective Cooling Fin

A thin rectangular fin with a prescribed base temperature and convective cooling (Robin boundary condition) on the top surface. This validates the implementation of convective heat transfer boundary conditions.

| Parameter | Value |
|-----------|-------|
| Length (L) | 1.0 m |
| Height (H) | 0.05 m |
| T_base (x=0) | 400 K |
| Ambient temperature (T_inf) | 300 K |
| Convection coefficient (h) | 25 W/m^2K |
| Thermal conductivity (k) | 237 W/mK (aluminum) |
| Thickness | 0.01 m |
| Mesh | 32x4 |

**Governing equation:** For a thin fin with convection on one surface, the 1D approximation gives T(x) = T_inf + (T_base - T_inf) * cosh(m*(L-x)) / cosh(m*L), where m = sqrt(h/(k*H)).

**Results:** The FEA temperature distribution along the fin length follows the analytical cosh profile. The fin parameter m = sqrt(25/(237*0.05)) = 1.454 1/m, giving a characteristic decay length of 0.688 m. The temperature at the fin tip matches the analytical value within 3%.

**Key finding:** The Robin boundary condition (convective cooling) is correctly implemented. The tributary length integration for boundary nodes produces accurate results, and the CG solver converges efficiently for the resulting SPD system.

![Cooling Fin - Temperature Distribution](docs/assets/images/thermal_fin/simulations/thermal_fin_temperature.png)

![Cooling Fin - Comparison with Analytical](docs/assets/images/thermal_fin/simulations/thermal_fin_validation.png)

### 13. Multi-Material Plate

A plate composed of two materials (steel on the left half, aluminum on the right half) with different thermal conductivities, subjected to prescribed temperatures on the left and right edges. This tests the solver's ability to handle material interfaces with discontinuous conductivity.

| Parameter | Value |
|-----------|-------|
| Total length | 1.0 m |
| Left half | Steel (k1=45 W/mK), L1=0.5 m |
| Right half | Aluminum (k2=237 W/mK), L2=0.5 m |
| T_hot (left) | 500 K |
| T_cold (right) | 300 K |
| Thickness | 0.01 m |
| Mesh | 32x4 (16 elements per material) |

**Governing equation:** At the material interface (x=L/2), continuity of temperature and heat flux requires T_interface = (T_hot*k1/L1 + T_cold*k2/L2) / (k1/L1 + k2/L2). For equal-length halves, this gives T_interface = (500*45 + 300*237) / (45+237) = 333.7 K.

**Results:** The FEA interface temperature matches the analytical value within 1%. The temperature gradient is steeper in the steel (lower k) and shallower in the aluminum (higher k), as expected from the continuity of heat flux q = -k*dT/dx across the interface.

**Key finding:** The per-element thermal conductivity assembly correctly handles material discontinuities. The heat flux is continuous across the interface, confirming that the element assembly properly couples the two material regions.

![Multi-Material - Temperature Field](docs/assets/images/thermal_composite/simulations/thermal_composite_temperature.png)

![Multi-Material - Interface Temperature](docs/assets/images/thermal_composite/simulations/thermal_composite_interface.png)

### 14. Thermal Stress Coupling

A cantilever beam subjected to a linear temperature gradient (hot at bottom, cold at top), causing differential thermal expansion that induces bending. This demonstrates the thermoelastic coupling pipeline: thermal solve followed by structural solve with thermal loads.

| Parameter | Value |
|-----------|-------|
| Length (L) | 1.0 m |
| Height (H) | 0.25 m |
| T_hot (bottom) | 400 K |
| T_cold (top) | 300 K |
| Material | Steel (E=200 GPa, nu=0.3, alpha=12e-6 /K) |
| Thickness | 0.01 m |
| Mesh | 32x8 |

**Governing equation:** The thermal strain is epsilon_thermal = alpha * (T - T_ref), and the equivalent thermal load is f_thermal = integral(B^T * D * epsilon_thermal * dV). The structural solve gives the deformation due to differential thermal expansion.

**Results:** The thermal solve produces a linear temperature gradient from 400 K (bottom) to 300 K (top), matching the analytical solution. The structural solve produces an upward deflection (hot side expands more), with the tip displacement proportional to alpha * delta_T * L^2 / (2*H). The thermoelastic coupling correctly transfers the temperature field as a body force in the structural system.

**Key finding:** The thermal-to-structural coupling pipeline works end-to-end. The temperature field from the thermal solver is correctly converted to equivalent nodal forces in the structural solver, producing the expected thermoelastic deformation.

![Thermal Stress - Temperature Field](docs/assets/images/thermal_stress/simulations/thermal_stress_temperature.png)

![Thermal Stress - Structural Deformation](docs/assets/images/thermal_stress/simulations/thermal_stress_deformation.png)

![Thermal Stress - Bending Stress](docs/assets/images/thermal_stress/simulations/thermal_stress_stress_contour.png)

### 15. Cantilever Modal Analysis

Free vibration eigenvalue analysis of a slender clamped-free steel cantilever beam (`L=1.0 m, H=0.05 m, t=0.01 m`, 24x2 Q4 with SRI integration) solved via subspace iteration with Dirichlet DOF elimination, consistent mass matrix, and Rayleigh-Ritz projection.

| Mode | CrucibleFEA (Hz) | Euler-Bernoulli (Hz) | Relative Error |
|------|------------------|----------------------|----------------|
| Mode 1 (1st bending) | 41.41 | 40.90 | 1.24% |
| Mode 2 (2nd bending) | 257.81 | 256.31 | 0.58% |
| Mode 3 (3rd bending) | 715.67 | 717.68 | 0.28% |

![Modal Analysis - Mode Shapes](docs/assets/images/modal/simulations/modal_modes.png)

### 16. Geometric Nonlinearity (Total Lagrangian)

Large-deflection cantilever bending (`L=1.0 m, H=0.05 m, E=10 MPa`, 20x2 Q4) solved with incremental Total Lagrangian Newton-Raphson using Green-Lagrange strain and Second Piola-Kirchhoff stress. Captures membrane stress stiffening (`|uy| = 0.210 m` vs `0.213 m` linear) and axial foreshortening (`ux = -0.0270 m`).

![Geometric Nonlinearity - Load Displacement](docs/assets/images/nonlinear/simulations/nonlinear_load_disp.png)

![Geometric Nonlinearity - Deformed Configuration](docs/assets/images/nonlinear/simulations/nonlinear_deformed.png)

### 17. Node-to-Surface Contact

A crowned aluminum block (`1.0 m x 0.5 m`, 16x8 Q4, plane strain) pressed onto a rigid foundation at `y=0` under a 50,000 N distributed load. Solved in 5 active-set penalty iterations with 11/17 active contact nodes, `1.5e-12%` reaction equilibrium error, and `6.55e-8 m` maximum penetration.

![Contact Mechanics - Von Mises Stress](docs/assets/images/contact/simulations/contact_stress_contour.png)

### 18. 3D Aerospace Clevis / Lug Bracket (Gmsh T10)

Parametric Aluminum 7075-T6 clevis lug (`E = 71.7 GPa, nu = 0.33, yield = 503 MPa`) modeled in OpenCASCADE/Gmsh (`2,888` nodes, `1,478` T10 elements, `8,664` DOFs), clamped at the base and loaded with a cosine bearing pressure (`15,000 N` tensile pull) integrated over quadratic T6 bore faces. Recovers `36.0 MPa` net-section stress, `85.7 MPa` peak Von Mises stress, stress concentration factor `K_tn = 2.38`, and Factor of Safety `5.87`.

![3D Aerospace Lug Bracket - Von Mises Stress](docs/assets/images/lug_bracket/simulations/lug_bracket_stress.png)

### 19. 3D Rocket Chamber Wall (Coupled T10 Thermoelastic)

Quarter-symmetry Inconel 718 combustion chamber wall (`a = 50 mm, b = 62 mm, L = 60 mm`, `3,647` nodes, `1,930` T10 elements, `10,941` DOFs) subjected to `T_inner = 900 K`, `T_outer = 350 K`, and `10 MPa` internal pressure. The 3D thermal solve matches the logarithmic analytical profile within `0.037%`, and the coupled thermoelastic hoop stress matches the Lame + Timoshenko-Goodier analytical solution within `0.60%` L2 error.

![3D Rocket Chamber - Temperature Profile](docs/assets/images/nozzle_thermoelastic/simulations/nozzle_temperature.png)

![3D Rocket Chamber - Thermoelastic Stress Validation](docs/assets/images/nozzle_thermoelastic/simulations/nozzle_stress_validation.png)

### 20. 3D Linear Solver Scaling Benchmark

Benchmarked on 3D H8 cantilever meshes from `396` to `12,177` DOFs (`843,975` CSR non-zeros): at `12,177` DOFs, OpenMP-parallel `CG + Jacobi` (`1,422 ms`, `373` iterations) outperforms `Eigen SimplicialLDLT` (`5,120 ms`) by `3.6x`.

![3D Solver Scaling Benchmark](docs/assets/images/scaling/scaling_benchmark.png)

---

## Solver Architecture

### Element Formulations

| Element | DOF/Node | Gauss Points | Key Property |
|---------|----------|-------------|--------------|
| Bar | 1 (axial) | Exact | Truss element, constant stress |
| Q4 | 2 (ux, uy) | 2x2 | Bilinear quadrilateral, plane stress/strain |
| Q8 | 2 (ux, uy) | 3x3 | Serendipity quadratic quad, bending-accurate |
| T3 | 2 (ux, uy) | 1 | Linear triangle, complex geometry |
| H8 | 3 (ux, uy, uz) | 2x2x2 | Trilinear hexahedron for 3D |
| T4 | 3 (ux, uy, uz) | Exact | Linear tetrahedron for 3D |

### Assembly Process

1. **Element stiffness computation:** Each element computes its local stiffness matrix using numerical integration (Gauss quadrature) over the element domain.
2. **COO accumulation:** Element matrices are appended to a COO (Coordinate) sparse matrix in parallel using OpenMP.
3. **COO to CSR compression:** The COO matrix is converted to CSR (Compressed Sparse Row) format for efficient matrix-vector products during iterative solving.
4. **Boundary condition enforcement:** Dirichlet BCs are applied via the penalty method (large diagonal stiffness), preserving the symmetric positive definite structure.

### Solvers

| Solver | Type | When Used |
|--------|------|-----------|
| Cholesky | Direct | Small/medium systems, verification |
| CG | Iterative | Large systems, default for most cases |
| CG + Jacobi | Iterative + preconditioner | Ill-conditioned systems |
| CG + SSOR | Iterative + preconditioner | Better convergence for anisotropic meshes |
| CG + IC(0) | Iterative + preconditioner | Near-optimal for SPD systems |
| CG + Block Jacobi | Iterative + preconditioner | Parallel-friendly preconditioning |

### Adaptive Refinement Strategy

1. **Solve:** Compute displacement and stress fields on the current mesh.
2. **Recover:** Apply ZZ superconvergent patch recovery (SPR) to obtain smoothed nodal stresses from element centroid values using a least-squares polynomial fit.
3. **Estimate:** Compute per-element error indicators as the L2 norm of the difference between recovered and raw element stresses.
4. **Mark:** Flag elements with error indicators above the threshold theta (typically 0.3-0.5 of the maximum indicator).
5. **Refine:** Apply red-green refinement: marked elements are split (red), and surrounding elements are coarsened to maintain conformity (green).
6. **Repeat:** Return to step 1 with the refined mesh. Track convergence via GCI.

---

## Thermal Analysis

### Governing Equation

Steady-state heat conduction:

```
div(k * grad(T)) + Q = 0
```

where k is the thermal conductivity (W/mK), T is the temperature field (K), and Q is the volumetric heat generation rate (W/m^3).

### Weak Form and FEM Discretization

The weak form is obtained by multiplying by a test function and integrating by parts:

```
integral(k * grad(T) . grad(v) * dV) = integral(Q * v * dV) + integral(q * v * dA)
```

For Q4 thermal elements with 1 DOF per node (temperature), the element conductivity matrix is:

```
K_ij = integral(k * (dNi/dx * dNj/dx + dNi/dy * dNj/dy) * det(J) * t * dxi * deta)
```

This uses the same shape functions and 2x2 Gauss quadrature as the structural Q4 element.

### Boundary Conditions

| Type | Mathematical Form | Implementation |
|------|-------------------|----------------|
| Dirichlet | T = T_prescribed | Penalty method on thermal stiffness matrix |
| Neumann | -k * dT/dn = q_prescribed | Surface integral contribution to RHS |
| Robin | -k * dT/dn = h * (T - T_inf) | Adds h*T to K diagonal, h*T_inf to f RHS |

### Thermoelastic Coupling

The thermal load is converted to equivalent structural forces via:

```
f_thermal = integral(B^T * D * alpha * (T - T_ref) * dV)
```

where B is the strain-displacement matrix, D is the constitutive matrix, alpha is the thermal expansion coefficient, and T_ref is the reference temperature. This load is added to the structural RHS before solving for displacements.

---

## Validation Coverage

| Case | Dimension | Element | Analytical Reference | Max Error |
|------|-----------|---------|---------------------|-----------|
| Cantilever beam | 2D | Q4, Q8 | delta = PL^3/(3EI) | <1% (Q8) |
| Cook's membrane | 2D | Q4, Q8 | Tip displacement ~13.68 mm | <2% |
| Plate with hole | 2D | Q4, Q8 | Kirsch: sigma_max = 3*sigma_inf | <10% (uniform), <3% (adaptive) |
| L-bracket | 2D | Q4 | SCF ~2-3 at re-entrant corner | Qualitative match |
| Patch test | 2D | Q4, Q8 | Exact constant stress recovery | 0% (exact) |
| Michell truss | 2D | Bar | Hand calculation | <0.1% |
| Thick cylinder | 2D | Q4 | Lame solution (plane strain) | <2% |
| Adaptive refinement | 2D | Q4 | Kirsch SCF + GCI convergence | Converges to 3.0 |
| 1D heat conduction | 2D | Q4 thermal | Linear T(x) | 0% (exact) |
| Annular cylinder thermal | 2D | Q4 thermal | Logarithmic T(r) | <1% |
| Heat generation | 2D | Q4 thermal | Fourier series T_max | <2% |
| Convective fin | 2D | Q4 thermal | cosh profile | <3% |
| Multi-material plate | 2D | Q4 thermal | Interface T from flux continuity | <1% |
| Thermal stress coupling | 2D | Q4 + Q4 thermal | Thermoelastic bending | Qualitative match |
| Cantilever 3D | 3D | H8 | Euler-Bernoulli beam | <2% |
| Plate with hole 3D | 3D | H8 | 3D stress concentration | <10% |
| Lame 3D | 3D | H8 | Analytical thick cylinder | <3% |
| Modal analysis | 2D | Q4 (SRI) | Euler-Bernoulli modes 1 to 3 | 1.24% (Mode 1), 0.28% (Mode 3) |
| Geometric nonlinearity | 2D | Q4 (TL) | Stress stiffening + foreshortening | Converged (rel. res. 1.47e-7) |
| Contact mechanics | 2D | Q4 | Force equilibrium + Signorini | 1.5e-12% equilibrium error |

---

## Methodology

### Element Formulation

The Q4 element uses bilinear shape functions N_i(xi, eta) = 0.25(1 + xi_i*xi)(1 + eta_i*eta) on the natural coordinate domain [-1,1]^2. The Jacobian maps from natural to physical coordinates, and 2x2 Gauss quadrature integrates the stiffness matrix. The Q8 element adds 4 midside nodes with quadratic shape functions and uses 3x3 Gauss quadrature, providing exact representation of linear strain fields.

Shear locking in Q4 elements under bending is mitigated through selective reduced integration (SRI) and the B-Bar method, both implemented as alternative element formulations selectable at runtime.

### Assembly Process

The global stiffness matrix is assembled in COO format using OpenMP parallelization. Each thread maintains a local COO matrix, which is merged into the global matrix after parallel assembly. The COO format is natural for the append-only assembly pattern. Conversion to CSR format enables efficient SpMV (sparse matrix-vector product) for the CG solver.

### Solver Algorithms

The Cholesky solver performs in-place factorization K = LL^T followed by forward/backward substitution. The CG solver iterates with the standard algorithm: r_0 = b - K*x_0, p_0 = r_0, then for each iteration computes alpha = (r^T*r)/(p^T*K*p), updates x and r, and computes beta for the new search direction. Convergence is monitored via the residual norm, with a default tolerance of 1e-10.

### Adaptive Refinement Strategy

The ZZ SPR recovers nodal stresses by fitting a quadratic polynomial to element centroid stresses in a patch around each node using weighted least squares. The error indicator for each element is the L2 norm of the stress difference between the recovered and raw fields. Red-green refinement splits marked elements into four (red) and transitions the surrounding mesh (green) to maintain element conformity. The GCI provides asymptotic error estimation from a sequence of refined meshes.

---

## Project Structure

```
Crucible-FEA/
├── CMakeLists.txt                  # Build configuration
├── README.md
├── LICENSE
│
├── src/                            # C++ solver (header-only)
│   ├── fea.hpp                     # Assembly + solve orchestration
│   ├── fea_types.hpp               # Types, enums, globals
│   ├── elements.hpp                # 2D element stiffness (Bar, Q4, Q8, T3)
│   ├── elements_3d.hpp             # 3D element stiffness (H8, T4)
│   ├── locking_mitigation.hpp      # SRI, B-Bar methods
│   ├── sparse.hpp                  # COO/CSR sparse matrix
│   ├── solver.hpp                  # Cholesky + CG solvers
│   ├── preconditioners.hpp         # Jacobi, SSOR, IC(0), Block Jacobi
│   ├── mesh.hpp                    # Structured quad/hex mesher
│   ├── postprocess.hpp             # Stress recovery, Von Mises
│   ├── adaptivity.hpp              # ZZ SPR + red-green refinement
│   ├── convergence.hpp             # GCI, mesh convergence
│   ├── thermal.hpp                 # Thermal solver (heat conduction)
│   ├── nonlinear.hpp               # Newton-Raphson (Total Lagrangian)
│   ├── dynamics.hpp                # Newmark-beta, modal analysis
│   ├── contact.hpp                 # Node-to-surface penalty
│   │
│   ├── main_cantilever.cpp         # Structural validation cases
│   ├── main_cook.cpp
│   ├── main_plate_hole.cpp
│   ├── main_lbracket.cpp
│   ├── main_patch.cpp
│   ├── main_michell.cpp
│   ├── main_adapt_hole.cpp
│   ├── main_thermal.cpp            # Thick cylinder (Lame)
│   ├── main_cantilever_3d.cpp
│   ├── main_plate_hole_3d.cpp
│   ├── main_lame_3d.cpp
│   │
│   ├── main_thermal_1d.cpp         # Thermal benchmark cases
│   ├── main_thermal_annular.cpp
│   ├── main_thermal_heat_gen.cpp
│   ├── main_thermal_fin.cpp
│   ├── main_thermal_composite.cpp
│   ├── main_thermal_stress.cpp
│   │
│   └── fea_test.cpp                # Google Test suite (64 tests)
│
├── scripts/
│   ├── postprocess.py              # JSON to matplotlib PNGs
│   ├── convert_for_web.py          # JSON to browser-optimized Three.js data
│   └── run_all_sims.py             # Batch runner
│
├── docs/                           # Portfolio website
│   ├── index.html                  # Landing page
│   ├── cantilever.html             # Per-case pages with Three.js viewers
│   ├── cook.html
│   ├── lbracket.html
│   ├── patch.html
│   ├── plate_hole.html
│   ├── michell.html
│   ├── thermal_cylinder.html
│   ├── theory.html                 # FEA theory (shape functions, ZZ estimator)
│   ├── implementation.html         # Code architecture
│   ├── css/style.css               # Dark terminal theme
│   └── assets/
│       ├── js/                     # Three.js viewer components
│       ├── data/                   # Pre-processed browser JSON
│       └── images/                 # Generated PNG plots
│
├── output/                         # Simulation output (gitignored)
└── build/                          # CMake build (gitignored)
```

---

## How to Run

### Prerequisites

- C++20 compiler (Clang 14+ on macOS, GCC 12+ on Linux)
- CMake 3.20 or later
- OpenMP (for parallel assembly and SpMV)
- Eigen3 (optional, auto-detected for sparse direct `SimplicialLDLT` solving)
- Python 3.8+ with NumPy and Matplotlib (for postprocessing, optional)

### Build

```bash
cmake -B build && cmake --build build -j$(nproc)
```

### Unified CLI (`crucible`)

```bash
./build/crucible list
./build/crucible bench cantilever --solver eigen --bc elim --vtk --out output/cli_cantilever
./build/crucible bench cantilever_3d --solver eigen --bc elim --vtk --out output/cli_cantilever_3d
./build/crucible run path/to/job.json
```

### Run All Tests

```bash
./build/FEA_Tests
```

### Run Structural Benchmark Cases

```bash
./build/FEA_Cantilever 32              # Cantilever beam (32x8 mesh)
./build/FEA_Cantilever 32 --q8         # Cantilever with Q8 elements
./build/FEA_Cook 32                    # Cook's membrane (32x32)
./build/FEA_PlateHole 16               # Plate with hole (16x16)
./build/FEA_LBracket 32                # L-bracket (32x32)
./build/FEA_Patch                      # Patch test (4x4)
./build/FEA_Michell                    # Michell truss
./build/FEA_AdaptHole 8 --iters 4      # Adaptive refinement
./build/FEA_ThermalCylinder            # Thick cylinder (Lame)
./build/FEA_Cantilever3D               # 3D cantilever (H8)
./build/FEA_PlateHole3D                # 3D plate with hole (H8)
./build/FEA_Lame3D                     # 3D Lame problem (H8)
```

### Run Thermal Benchmark Cases

```bash
./build/FEA_Thermal1D                  # 1D heat conduction
./build/FEA_ThermalAnnular             # Annular cylinder thermal
./build/FEA_ThermalHeatGen             # Square plate with heat generation
./build/FEA_ThermalFin                 # Convective cooling fin
./build/FEA_ThermalComposite           # Multi-material plate
./build/FEA_ThermalStress              # Thermal stress coupling
./build/FEA_Modal                      # Cantilever modal analysis
./build/FEA_Nonlinear                  # Total Lagrangian large deflection
./build/FEA_Contact                    # Node-to-surface contact
```

### Post-Process

```bash
# Generate all plots for a single case
python3 scripts/postprocess.py output/cantilever_32/ --all

# Generate PNGs for all cases
python3 scripts/postprocess.py output/ --all-cases

# Convert for web viewer
python3 scripts/convert_for_web.py output/

# Preview portfolio site
python3 -m http.server -d docs 8765
open http://localhost:8765
```

---

## References

1. Cook, R.D., Malkus, D.S., Plesha, M.E., and Witt, R.J., "Concepts and Applications of Finite Element Analysis", 4th ed., Wiley, 2001.
2. Hughes, T.J.R., "The Finite Element Method: Linear Static and Dynamic Finite Element Analysis", Dover, 2000.
3. Zienkiewicz, O.C., Taylor, R.L., and Zhu, J.Z., "The Finite Element Method: Its Basis and Fundamentals", 7th ed., Butterworth-Heinemann, 2013.
4. Bathe, K.J., "Finite Element Procedures", 2nd ed., Watertown, MA, 2014.
5. Belytschko, T., Liu, W.K., Moran, B., and Elkhodary, K., "Nonlinear Finite Elements for Continua and Structures", 2nd ed., Wiley, 2013.
6. Zienkiewicz, O.C. and Zhu, J.Z., "The superconvergent patch recovery and a posteriori error estimates", International Journal for Numerical Methods in Engineering, 33(7), 1331-1364, 1992.

---

## Contributing

Contributions, bug reports, and validation benchmarks are welcome via GitHub issues and pull requests.

---

## License

This project is licensed under the MIT License. See the [LICENSE](LICENSE) file for details.
