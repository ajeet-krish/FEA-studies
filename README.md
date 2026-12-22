# CrucibleFEA Studies: Solver Product Portal and FEA Case Studies

[![C++20](https://img.shields.io/badge/C%2B%2B-20-blue.svg?logo=cplusplus&logoColor=white)](https://en.cppreference.com/w/cpp/20)
[![Platform](https://img.shields.io/badge/Platform-macOS%20%7C%20Linux-lightgrey.svg)]()
[![Product](https://img.shields.io/badge/Solver%20Product-crucible--fea-1B4965.svg)](https://github.com/ajeet-krish/crucible-fea)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

**Primary point of contact for the CrucibleFEA solver:** [https://ajeet-krish.github.io/FEA-studies/](https://ajeet-krish.github.io/FEA-studies/)

- [Solver Product Guide](https://ajeet-krish.github.io/FEA-studies/#/) explains the product, capabilities, architecture, verification, ecosystem, and repository links.
- [Case Studies](https://ajeet-krish.github.io/FEA-studies/#/case-studies) indexes the twelve aerospace, space, robotics, and motorsport hardware studies.
- [Validation & Verification](https://ajeet-krish.github.io/FEA-studies/#/validation) separates current product V&V benchmarks from six pinned study benchmark and method chapters.

Solver product repository: [https://github.com/ajeet-krish/crucible-fea](https://github.com/ajeet-krish/crucible-fea)

## What Is CrucibleFEA?

Before aerospace, space, or robotics teams build physical hardware, they run computer simulations to make sure parts will not bend, crack, overheat, or shake apart. **Finite Element Analysis (FEA)** does this by dividing a 3D CAD part into thousands of tiny virtual building blocks (elements) and solving physics equations across all of them at once.

**CrucibleFEA** is a deterministic, fail-closed finite element solver written from scratch in C++20 for structural, thermal, thermoelastic, buckling, plasticity, and contact mechanics, with built-in verification and one-way FSI/CHT coupling. The current product README describes an agent-first solver built for solo engineers, hardware startups, and AI coding agents: every job follows validate, plan, approval-gated run, and report, with compact JSON on stdout and fail-closed exit code 8 when a mandatory check fails. The product README reports 147 Google Tests plus the C ABI smoke test passing. The [Solver Product Guide](https://ajeet-krish.github.io/FEA-studies/#/) on the website is the primary product explanation; the standalone [crucible-fea](https://github.com/ajeet-krish/crucible-fea) repository owns the C++20 kernel, CLI, JSON contract, schemas, tests, reports, MCP wrapper, and product docs.

This repository owns the case-study drivers, CAD models, generated results, publication scripts, and the interactive website. Its study drivers consume a pinned solver release (`crucible-fea` v1.0.0) through CMake FetchContent. The twelve case studies and the study benchmark chapters on the website were generated with that pinned solver and are labeled with the pin; current product main may report newer capabilities and counts.

## Contents

1. [Aerospace, Space & Robotics Case Studies](#aerospace-space--robotics-case-studies)
   - [1. Aircraft Attachment Bracket (Lug Bracket)](#1-aircraft-attachment-bracket-lug-bracket)
   - [2. Rocket Engine Chamber Wall (Thermal + Pressure)](#2-rocket-engine-chamber-wall-thermal--pressure)
   - [3. Actively Cooled Rocket Thrust Chamber](#3-actively-cooled-rocket-thrust-chamber)
   - [4. Space Telescope Mount (Launch, Vibration & Heat Isolation)](#4-space-telescope-mount-launch-vibration--heat-isolation)
   - [5. Humanoid Robot Joint Housing](#5-humanoid-robot-joint-housing)
   - [6. CubeSat Spacecraft Vacuum Cooler](#6-cubesat-spacecraft-vacuum-cooler)
   - [7. Hypersonic Titanium Grid Fin](#7-hypersonic-titanium-grid-fin)
   - [8. Supercar Vented and Cross-Drilled Brake Rotor](#8-supercar-vented-and-cross-drilled-brake-rotor)
   - [9. Monolithic Compliant Robotic Gripper](#9-monolithic-compliant-robotic-gripper)
   - [10. Mars Rover Compliant Titanium Flex Wheel](#10-mars-rover-compliant-titanium-flex-wheel)
   - [11. Motorsport Suspension Upright](#11-motorsport-suspension-upright)
   - [12. GT Swan-Neck Rear Wing (One-Way FSI)](#12-gt-swan-neck-rear-wing-one-way-fsi)
2. [How CrucibleFEA Works & Accuracy Checks](#how-cruciblefea-works--accuracy-checks)
   - [Virtual Building Blocks & Avoiding Stiffness Errors](#virtual-building-blocks--avoiding-stiffness-errors)
   - [Fast Solvers for Large 3D Parts](#fast-solvers-for-large-3d-parts)
   - [Heat Flow & Deep-Space Cooling](#heat-flow--deep-space-cooling)
   - [Vibration, Heavy Bending & Touching Parts](#vibration-heavy-bending--touching-parts)
   - [Master Accuracy Scorecard](#master-accuracy-scorecard)
3. [Repository Structure](#repository-structure)
4. [Build & Execution](#build--execution)
5. [References & License](#references--license)

## Aerospace, Space & Robotics Case Studies

All twelve hardware studies start from parametric 3D CAD models (`cad/*.geo` / `cad/*.step`), are divided into curved 10-node tetrahedral blocks (`T10`) for high accuracy, solved in C++20 with the pinned `crucible-fea` v1.0.0 release, and exported as 300-DPI charts and interactive 3D web models.

### 1. Aircraft Attachment Bracket (Lug Bracket)

**What it is:** A heavy-duty aluminum bracket (7075-T6, an aerospace alloy) used to connect structural beams with a steel pin.
**The test:** The base is bolted down while a **15.0 kN** pull (about **3,370 lbs**, or the weight of a compact car) is spread smoothly across the upper half of the pin hole.
**Why it matters:** Sharp corners and circular holes concentrate force, just like tearing a sheet of paper from a small notch. The simulation finds the exact peak stress around the hole so engineers know how much margin remains before the metal permanently bends.

| Result | CrucibleFEA Value | What It Means in Plain English |
| - | -: | - |
| Peak Stress (Von Mises) | 85.64 MPa | Highest combined stress at the left and right sides of the pin hole |
| Stress Concentration ($K_{tn}$) | 2.38x | Stress at the hole edge is 2.38 times higher than the average stress across the metal |
| Safety Margin (Factor of Safety) | 5.87x | The bracket can carry nearly 6 times this load before permanently bending |

![Lug Bracket Von Mises Stress](docs/assets/images/lug_bracket/simulations/lug_bracket_stress.png)

![Pin Bore Circumferential Stress vs Cosine Bearing Pressure](docs/assets/images/pub/lug_bore_circumferential.png)

![Net-Section Ligament Stress Classification Line](docs/assets/images/pub/lug_ligament_scl.png)

### 2. Rocket Engine Chamber Wall (Thermal + Pressure)

**What it is:** A thick-walled cylindrical section of a rocket engine combustion chamber made of Inconel 718 (a heat-resistant nickel superalloy).
**The test:** The inner wall is heated to **900 K** (627 C, glowing hot) while the outer wall stays at **350 K** (77 C), combined with **20 MPa** of internal combustion pressure (about 200 times atmospheric pressure).
**Why it matters:** Heat makes metal expand. Because the cool outer wall holds back the hotter inner wall, the inner surface gets squeezed intensely while the outer surface gets stretched. This model is simple enough to have an exact textbook formula, making it a critical accuracy check for our 3D solver.

| Accuracy Check | Measured Difference | What It Means in Plain English |
| - | -: | - |
| Temperature Profile Error | 0.037% | Matches the exact textbook heat curve through the wall to within 0.04% |
| Hoop Stress Error | 0.58% | Matches the combined pressure + heat stress textbook formula within 0.6% |
| Peak Combined Stress | 1,389.5 MPa | Extreme thermal squeezing on the hot inner wall |

![Nozzle Thermoelastic 3-Panel Validation](docs/assets/images/pub/nozzle_validation_3panel.png)

![Nozzle Through-Wall ASME Stress Linearization](docs/assets/images/pub/nozzle_stress_linearization.png)

### 3. Actively Cooled Rocket Thrust Chamber

**What it is:** A two-metal rocket engine wall with six built-in cooling channels. A copper alloy inner liner (CuCrZr) pulls heat away fast, while an outer nickel jacket (Inconel 718) holds the pressure.
**The test:** Superheated combustion gas (**2,600 K**) heats the inside while freezing liquid fuel (**120 K**, -153 C) rushes through the internal channels under **15 MPa** of coolant pressure and **10 MPa** of chamber pressure.
**Why it matters:** Without active cooling, a rocket engine melts in seconds. This two-material simulation tracks how well the cooling channels keep the copper below its softening point and checks that the outer jacket stays safely intact.

| Result | CrucibleFEA Value | What It Means in Plain English |
| - | -: | - |
| Heat Input / Energy Balance Error | 36.12 kW / 4.0e-14% | 100% of the heat entering from combustion is accounted for leaving into the coolant |
| Peak Copper / Jacket Temperature | 751.6 K / 521.5 K | Cooling keeps the copper liner safely below its melting and softening limits |
| Copper Liner Peak Stress | 849.0 MPa | High thermal squeezing in the thin ribs between coolant channels |
| Nickel Jacket Peak Stress / Safety Margin | 817.4 MPa / 1.27x | Outer structural shell remains elastic with positive margin |

![Regen Chamber Mid-Plane Thermal and Von Mises Cross Section](docs/assets/images/pub/regen_cross_section.png)

![Regen Chamber Radial Rib vs Channel Paths](docs/assets/images/pub/regen_radial_paths.png)

![Regen Chamber Margin and Energy Balance](docs/assets/images/pub/regen_margin_balance.png)

### 4. Space Telescope Mount (Launch, Vibration & Heat Isolation)

**What it is:** A precision titanium (Ti-6Al-4V) three-legged flexure mount that holds a star tracker or space telescope camera onto a spacecraft.
**The test:** Evaluated across three spaceflight hurdles: (1) surviving **15g** rocket launch acceleration with a 2.5 kg camera, (2) checking its natural vibration speeds so rocket shaking does not resonate with it, and (3) warming the aluminum spacecraft body by **+60 K** to see if the mount twists the camera's aim.
**Why it matters:** If a spacecraft body warms up in sunlight and expands, a rigid mount would bend the telescope and ruin its aim. Thin titanium blades flex just enough to absorb that expansion while staying stiff enough to survive launch.

| Qualification Check | CrucibleFEA Value | What It Means in Plain English |
| - | -: | - |
| Launch Stress / Safety Margin | 8.25 MPa / 106.7x | Easily survives 15g rocket launch loads with massive margin |
| Lowest Vibration Speeds (Modes 1 & 2) | 1,709.9 / 1,710.4 Hz | Over 17x stiffer than the 100 Hz minimum required by rocket launch providers |
| Thermal Isolation Stress | 167.7 MPa | Flexure blades absorb spacecraft expansion safely (5.25x margin) |
| Camera Shift / Aiming Tilt | -12.09 um / 0.82 urad | Keeps the camera aimed steady to under one-millionth of a radian (about 0.00005 degrees) |

![Bipod Flexure 6-Mode Natural Frequency Spectrum](docs/assets/images/pub/bipod_modal_spectrum.png)

![Bipod Flexure Multi-Load-Case Stress Envelope](docs/assets/images/pub/bipod_loadcase_comparison.png)

![Bipod Flexure Optical Pad Vertical Deflection Map](docs/assets/images/pub/bipod_optical_pad_map.png)

### 5. Humanoid Robot Joint Housing

**What it is:** A lightweight, finned aluminum (7075-T6) outer shell for a humanoid or quadruped robot's hip/knee actuator (motor + gearbox + bearing).
**The test:** Combines **85 W** of continuous electric motor heat with a **4.5 kN** impact shock (about 1,000 lbs of landing force) on the bearing seat and **120 N m** of twisting torque.
**Why it matters:** High-performance robot joints fail in two hidden ways: overheating demagnetizes the motor, and heavy impacts squeeze the circular bearing seat out-of-round ("ovalization"), causing the joint to bind or wear out early.

| Result | CrucibleFEA Value | What It Means in Plain English |
| - | -: | - |
| Operating Temperature | 74.2 C to 77.0 C | Cooling fins keep the motor well below the 105 C magnet-damage limit |
| Peak Stress / Safety Margin | 196.3 MPa / 2.56x | Survives combined heat, shock, and twisting torque with 2.56x margin |
| Bearing Seat Out-of-Roundness | 88.07 um | Bearing bore stays circular within 0.088 mm (about the thickness of a human hair) |

![Actuator Bearing Bore Radial Ovalization Polar Plot](docs/assets/images/pub/actuator_bore_ovalization.png)

![Actuator Mid-Plane Thermal and Stress Cross Section](docs/assets/images/pub/actuator_cross_section.png)

### 6. CubeSat Spacecraft Vacuum Cooler

**What it is:** A small satellite (CubeSat) electronics cooling panel combining an aluminum radiator shell with an embedded copper heat spreader.
**The test:** Three onboard electronics chips dump **19 W** of heat into the copper spreader in the vacuum of space, where there is no air for cooling fans and heat can only leave by glowing away as infrared radiation into **4 K** (-269 C) deep space.
**Why it matters:** In orbit, electronics overheat quickly without a clear heat path. Furthermore, because aluminum and copper expand at different rates when warm, the bond between them builds up internal stress.

| Result | CrucibleFEA Value | What It Means in Plain English |
| - | -: | - |
| Radiation Solver Convergence | 4 iterations | Nonlinear deep-space radiation equation settles in 4 steps (0.00% heat error) |
| Electronics Pad Temperatures | 41.1 C / 40.8 C / 40.4 C | Copper spreads heat evenly, keeping all chips well below the 85 C limit |
| Aluminum / Copper Stress Margins | 196.5 MPa (1.40x) / 66.7 MPa (3.30x) | Both metals safely handle the thermal expansion mismatch |

![CubeSat Thermal Qualification and CTE-Mismatch Margins](docs/assets/images/pub/cubesat_thermal_budget.png)

![CubeSat Bimetallic Surface Temperature and Interface Stress](docs/assets/images/pub/cubesat_bimetallic_slice.png)

### 7. Hypersonic Titanium Grid Fin

**What it is:** A reusable-booster waffle-lattice steering fin machined from solid Ti-6Al-4V titanium.
**The test:** Mach 4 reentry heating to 1,150 K stagnation air with radiative cooling, 85 kPa leading-edge pressure, 18 kPa internal cell drag, coupled thermal expansion, and 3D vibration extraction.
**Why it matters:** A booster fin must survive glowing leading-edge heat and supersonic drag without fluttering or losing strength. The full study is on the website at [Chapter 07](https://ajeet-krish.github.io/FEA-studies/#/grid-fin).

| Result | CrucibleFEA Value | What It Means in Plain English |
| - | -: | - |
| Leading-Edge / Shaft Temperature | 898 K / 320 K | Glowing leading edges while the bolted shaft stays cool |
| Max Tip Deflection | 2.64 mm | Stiff waffle frame resists Mach 4 drag |
| Peak Stress / Safety Margin | 182.1 MPa / 4.83x | Healthy margin below the Ti-6Al-4V bending limit |
| First Natural Mode | 198.4 Hz | Clears the 20 to 120 Hz booster buffet band |

### 8. Supercar Vented and Cross-Drilled Brake Rotor

**What it is:** A G3000 cast-iron racing brake rotor with 18 internal cooling vanes, 24 spiral cross-drilled holes, and a 5-lug mounting hat.
**The test:** A 3.0-second emergency stop from 200 mph at 260 kW, stepped every 0.30 seconds, with airflow and radiation cooling, 270 rad/s spin, and 7.5 kN caliper drag.
**Why it matters:** The friction track heats to over 200 C while the hub stays near ambient, creating thermal shock around the cooling holes on top of spin stress. The full study is on the website at [Chapter 08](https://ajeet-krish.github.io/FEA-studies/#/brake-rotor).

| Result | CrucibleFEA Value | What It Means in Plain English |
| - | -: | - |
| Peak Friction Track Temperature | 223.4 C | 196 C temperature jump in three seconds |
| Wheel Hub Hat Temperature | 26.9 C | Vented hat keeps the wheel bearings cool |
| Max Rotor Distortion | 0.43 mm | Outward thermal and centrifugal expansion |
| Peak Combined Stress / Margin | 299.8 MPa / 1.07x | Thermal shock, spin, and caliper drag together |

### 9. Monolithic Compliant Robotic Gripper

**What it is:** A single-piece Ti-6Al-4V robot gripper with 2.8 mm living-hinge flexures and no gears, pins, or bearings.
**The test:** The rear base is bolted down while 1,200 N pulls the central actuator pin, measuring jaw closure, stroke amplification, yield margin, and infinite-life fatigue margin.
**Why it matters:** Compliant mechanisms promise zero backlash and no lubrication, but thin hinges must survive millions of cycles. The full study is on the website at [Chapter 09](https://ajeet-krish.github.io/FEA-studies/#/compliant-gripper).

| Result | CrucibleFEA Value | What It Means in Plain English |
| - | -: | - |
| Actuator Pull Stroke | 0.43 mm | Backward travel of the central pull pin |
| Total Jaw Pinch Closure | 3.22 mm | Combined inward travel of both jaw pads |
| Motion Amplification | 7.55x | Jaws close 7.55 times farther than the actuator moves |
| Peak Hinge Stress / Fatigue Margin | 234.9 MPa / 1.92x | Infinite-life Goodman margin for over 10 million cycles |

### 10. Mars Rover Compliant Titanium Flex Wheel

**What it is:** A 320 mm titanium wheel with 24 traction grousers, an 8-bolt hub, and six curved C-spring spokes that replace rubber tires.
**The test:** The axle hub is held fixed while a 2,500 N radial rock strike and 600 N lateral slope load hit the bottom tread, followed by 3D modal extraction.
**Why it matters:** Rubber cracks and deflates in the Martian cold, so curved titanium spokes must cushion impacts while keeping stress far below yield. The full study is on the website at [Chapter 10](https://ajeet-krish.github.io/FEA-studies/#/rover-wheel).

| Result | CrucibleFEA Value | What It Means in Plain English |
| - | -: | - |
| Radial Rim Flex / Stiffness | 0.218 mm / 11,488 N/mm | Curved spokes act as built-in suspension |
| Peak Stress / Safety Margin | 75.6 MPa / 11.6x | Large margin for sharp Martian rocks |
| Mode 1 (Hub-Rim Axial) | 204.6 Hz | Lowest natural vibration mode of the wheel |
| Modes 2 and 3 (Radial Bending) | 402.1 / 402.5 Hz | Symmetric six-spoke vibration pair |

### 11. Motorsport Suspension Upright

**What it is:** A CNC-machined 7075-T6 aluminum upright with upper and lower ball-joint bosses, a tapered steering arm, twin caliper ears, and triangular weight-relief pockets.
**The test:** Simultaneous 8.5 kN (3g) bump, 4.2 kN (1.5g) cornering, and 4.2 kN (1.5g) braking loads, plus 3.6 kN caliper reaction and a wheel-bearing bore roundness check.
**Why it matters:** Every tire force passes through the upright, and an out-of-round bearing bore binds the wheel. The full study is on the website at [Chapter 11](https://ajeet-krish.github.io/FEA-studies/#/suspension-upright).

| Result | CrucibleFEA Value | What It Means in Plain English |
| - | -: | - |
| Max Upright Deflection | 0.302 mm | High stiffness preserves suspension alignment |
| Peak Combined Stress | 91.8 MPa | Combined bump, cornering, and braking loadcase |
| Safety Margin (Factor of Safety) | 5.48x | Wide fatigue and impact margin on 7075-T6 |
| Bearing Bore Out-of-Roundness | 53.2 um | Bearing diameter distortion under 0.07 mm |

### 12. GT Swan-Neck Rear Wing (One-Way FSI)

**What it is:** A two-material half-span rear wing assembly with a quasi-isotropic CFRP wing and endplate bonded to a 6061-T6 aluminum swan-neck pylon, clevis, and mounting foot.
**The test:** AK-Vortex 3D CFD surface pressures scaled to 200 km/h map onto quadratic Tet10 meshes for four variants (V1 to V4, 680 or 980 mm pylon stance, 8 or 12 deg angle of attack, optional Gurney) with 1g gravity.
**Why it matters:** The swan-neck mount keeps the lower suction surface free of wakes while creating an eccentric load path into four trunk bolts. The full study is on the website at [Chapter 12](https://ajeet-krish.github.io/FEA-studies/#/gt-wing-fsi).

| Result | CrucibleFEA Value | What It Means in Plain English |
| - | -: | - |
| Peak Tip Deflection (V1 to V4) | 0.38 mm to 0.62 mm | All variants pass the one-way FSI deflection gate |
| Wingtip Twist | -0.08 to -0.11 deg | Small twist keeps aerodynamic load assumptions valid |
| Aluminum Nominal Stress / Min Yield SF | 4.88 to 6.91 MPa / 40.0 | Concentrated at the swan-neck throat and clevis |
| FSI Downforce Conservation Error | 1.53% to 2.31% | Mapped surface loads conserve integrated downforce |

## How CrucibleFEA Works & Accuracy Checks

The implementation notes and benchmark results below describe the pinned `crucible-fea` v1.0.0 study suite. Current product main capabilities, verification benchmarks, exit codes, and ecosystem links are summarized on the website [Solver Product Guide](https://ajeet-krish.github.io/FEA-studies/#/); the [crucible-fea](https://github.com/ajeet-krish/crucible-fea) repository remains the source of truth for current solver behavior.

Every piece of CrucibleFEA is built in clean C++20 header modules under `src/` and checked against textbook math before being trusted on complex 3D hardware.

### Virtual Building Blocks & Avoiding Stiffness Errors

`elements.hpp` and `elements_3d.hpp` define the virtual building blocks used to approximate 2D plates and 3D solids: simple 4-node squares (`Q4`), higher-precision 8-node curved squares (`Q8`), 8-node bricks (`H8`), and 10-node curved pyramids (`T10`).

- **Basic Sanity Checks (Patch & Truss Tests)**: Stretching a block uniformly recovers the exact textbook stress with **0.00% error**, and a 3-bar truss matches exact hand-calculated deflections.
- **Fixing Artificial Stiffness ("Shear Locking")**: Simple 4-node square blocks (`Q4`) act artificially stiff when bent, under-predicting how far a beam bends. Upgrading to 8-node curved blocks (`Q8`) fixes this completely, matching textbook beam bending within **1%**. Around circular holes, the solver automatically zooms in and splits blocks where stress changes fastest, converging to the exact **3.00x** textbook stress spike.

![Cantilever and Cook Q4 vs Q8 Convergence](docs/assets/images/pub/bending_convergence_loglog.png)

![Plate with Hole Adaptive SCF Convergence](docs/assets/images/pub/plate_hole_scf_dofs.png)

### Fast Solvers for Large 3D Parts

Breaking a 3D part into thousands of blocks creates a giant system of simultaneous equations (often 30,000 to 90,000+ unknowns). CrucibleFEA stores only the non-zero connections (`sparse.hpp`), locks down bolted surfaces cleanly, and offers two solvers: a direct matrix solver (`Eigen::SimplicialLDLT`) for high precision on medium models and a multi-core iterative solver (`OpenMP PCG`) for large 3D meshes.

On 3D scaling tests up to 12,177 unknowns, the multi-core iterative solver scales nearly linearly and runs **4.8x faster** than the direct solver (270 ms vs. 1,302 ms).

![3D Solver Complexity Scaling and Speedup](docs/assets/images/pub/scaling_loglog_speedup.png)

### Heat Flow & Deep-Space Cooling

`thermal.hpp` and `thermal_3d.hpp` simulate how heat conducts through solids, transfers into flowing air or liquid coolant, and radiates into deep space (which scales with temperature to the fourth power, $T^4$). Six textbook heat benchmarks confirm accuracy from **0.00% to under 3%** across 1D bars, curved rings, cooling fins, and multi-metal plates.

![Thermal V&V Suite Analytical Centerlines](docs/assets/images/pub/thermal_suite_centerlines.png)

### Vibration, Heavy Bending & Touching Parts

- **Natural Vibration (`dynamics.hpp`)**: Finds the frequencies at which a structure naturally rings like a tuning fork. Beam vibration modes 1 to 3 match textbook theory within **1.24% / 0.58% / 0.28%**.
- **Heavy Bending (`nonlinear.hpp`)**: Standard linear math assumes parts barely move. When a flexible beam bends dramatically, CrucibleFEA updates the geometry step-by-step to capture true large-deflection stiffening and **-27.0 mm** of tip pull-back.
- **Touching Parts (`contact.hpp`)**: Simulates a curved aluminum block pressing onto a rigid floor without letting the virtual meshes pass through each other, settling cleanly in 5 iterations with **1.5e-12%** force balance error.

![Modal Centerline Shapes and Frequency Error](docs/assets/images/pub/modal_shapes_validation.png)

![Total Lagrangian Load-Deflection and Foreshortening](docs/assets/images/pub/nonlinear_validation.png)

![Contact Interface Stress and Normal Displacement](docs/assets/images/pub/contact_interface_profile.png)

### Master Accuracy Scorecard

![CrucibleFEA Master Verification Accuracy Scorecard](docs/assets/images/pub/vv_master_scorecard.png)

## Repository Structure

```text
FEA-studies/
├── studies/                    # C++20 case-study, benchmark and hardware drivers
├── cad/                        # Parametric CAD scripts (.geo), STEP files and meshes
├── web/                        # React + TypeScript + Three.js interactive website
├── docs/                       # Built static website for GitHub Pages
├── scripts/                    # Publication plots, web export, postprocessing and study resource checks
├── CMakeLists.txt              # Fetches pinned crucible-fea release and builds study drivers
└── README.md
```

The solver kernel, CLI, JSON job contract, verification, report generation,
schemas, tests, examples and agent documentation live in the companion product
repository: [ajeet-krish/crucible-fea](https://github.com/ajeet-krish/crucible-fea).
See its README and `docs/agent-usage.md` for installation, the `crucible`
command, resource profiles, verification verdicts, reports and MCP tools.

## Build & Execution

### Prerequisites

- C++20 compiler (Clang 14+ on macOS, GCC 12+ on Linux)
- CMake 3.15+, OpenMP, Eigen3, Gmsh 4+ (for regenerating meshes from CAD)
- Python 3.9+ with NumPy and Matplotlib (for charts)
- Node.js 20+ (only if rebuilding the `web/` frontend)

### Build against the pinned solver release

The study drivers consume `crucible-fea` v1.0.0 through CMake FetchContent.
For local solver development or offline builds, point CMake at a local product checkout:

```bash
cmake -B build -DCRUCIBLE_FEA_SOURCE_DIR=../crucible-fea
cmake --build build --parallel
```

With the remote published, plain `cmake -B build` fetches the pinned tag
`v1.0.0`; override with `-DCRUCIBLE_FEA_TAG=v1.0.0`.

### Run the hardware case studies

```bash
./build/FEA_LugBracket
./build/FEA_NozzleThermoelastic
./build/FEA_RegenChamber
./build/FEA_BipodFlexure
./build/FEA_ActuatorHousing
./build/FEA_CubeSatRadiator
```

The solver accuracy tests and automated test suite live in the product repo.
Its current README reports 147 Google Tests plus the C ABI smoke test passing.
This repo carries the published case-study narrative, generated study data, CAD
and the interactive website, and keeps the study drivers pinned to `v1.0.0`
unless `CRUCIBLE_FEA_TAG` is changed deliberately. To run an agent-driven
analysis directly on a mesh, install the product repo and use its `crucible` CLI
or MCP server.

### Regenerate charts, web data and preview the website

```bash
python3 scripts/run_all_sims.py
python3 scripts/export_web_data.py
python3 scripts/generate_publication_plots.py

# Rebuild the website into docs/
cd web && ./node_modules/.bin/tsc -b --pretty false && ./node_modules/.bin/vite build

# Preview the interactive website locally
python3 -m http.server -d docs 8765
```

### Study resource measurement

```bash
python3 scripts/measure_resources.py
python3 scripts/measure_resources.py --baseline scripts/resource-baseline.json
```

## References & License

1. Cook, R.D., Malkus, D.S., Plesha, M.E., and Witt, R.J., *Concepts and Applications of Finite Element Analysis*, 4th ed., Wiley, 2001.
2. Hughes, T.J.R., *The Finite Element Method: Linear Static and Dynamic Finite Element Analysis*, Dover, 2000.
3. Zienkiewicz, O.C., Taylor, R.L., and Zhu, J.Z., *The Finite Element Method: Its Basis and Fundamentals*, 7th ed., Butterworth-Heinemann, 2013.
4. Bathe, K.J., *Finite Element Procedures*, 2nd ed., Watertown, MA, 2014.
5. ASME V&V 10, *Guide for Verification and Validation in Computational Solid Mechanics*, American Society of Mechanical Engineers.

Licensed under the MIT License. See [LICENSE](LICENSE) for details.
