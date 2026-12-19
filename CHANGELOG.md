# Changelog

## [Unreleased]
### Changed
- Solver kernel, `crucible` CLI, job contract, verification, reports, MCP wrapper,
  product tests and product agent docs moved to https://github.com/ajeet-krish/crucible-fea.
- Study and benchmark drivers moved to `studies/`; this repository builds them
  against a pinned `crucible-fea` release through CMake FetchContent.
- Repository renamed to FEA-studies; website, CAD and driver links updated.

### Added
- Thermal solver: steady-state heat conduction with Dirichlet, Neumann, and Robin (convective) boundary conditions.
- Thermal element formulation: Q4 thermal element (1 DOF per node, 2x2 Gauss quadrature).
- Thermoelastic coupling: temperature field from thermal solver converted to equivalent structural loads.
- 6 thermal benchmark cases with analytical solutions:
  - 1D heat conduction (linear T(x), exact to machine precision).
  - Annular cylinder thermal (logarithmic T(r), within 1%).
  - Square plate with heat generation (Fourier series T_max, within 2%).
  - Convective cooling fin (cosh profile, within 3%).
  - Multi-material plate (interface T from flux continuity, within 1%).
  - Thermal stress coupling (thermoelastic bending).
- 3D element support: H8 trilinear hexahedron and T4 linear tetrahedron.
- Advanced solver features: Jacobi, SSOR, IC(0), and Block Jacobi preconditioners for CG solver.
- Nonlinear solver: Newton-Raphson with Total Lagrangian formulation.
- Dynamics: Newmark-beta time integration and modal analysis.
- Contact: Node-to-surface penalty method.
- Locking mitigation: Selective Reduced Integration (SRI) and B-Bar methods.
- 3D validation cases: cantilever (H8), plate with hole (H8), Lame thick cylinder (H8).

### Removed
- Qt 6 desktop application code: `src/desktop/`, `desktop/`, `build-desktop.sh`, `build-desktop/`.
- Desktop-specific CMake configuration (`CRUCIBLE_FEA_DESKTOP` option, Qt 6 dependencies, macOS bundle, convenience targets, benchmark executable).

### Changed
- Project scope pivoted from structural-only to structural + thermal solver.
- Test count updated from 22 to 64 Google Test cases.
- AGENTS.md updated: removed desktop application plan, added thermal solver architecture, updated verification checklist.
- README.md updated: added thermal analysis section, 3D element documentation, advanced solver features.

## [0.9.0] - 2025-08-21
### Added
- Qt Desktop Application structure in `src/desktop/`.
- CMake configuration for Qt 6 desktop application (`CRUCIBLE_FEA_DESKTOP` option).
- macOS `.app` bundle support (`MACOSX_BUNDLE TRUE` in CMake).
- Install target for macOS (`cmake --install` copies to /Applications).
- App icon (`desktop/icon.icns`) embedded in .app bundle Resources.
- `build-desktop.sh` one-command build + install + launch script.
- CMake convenience targets: `run-desktop`, `install-desktop`.
- **StressHistogram** plot widget: element stress distribution (sigma_xx, sigma_yy, von_mises).
- **EnergyBalanceChart** plot widget: strain energy vs work done comparison bar chart.
- **DisplacementLineChart** plot widget: displacement profile along mesh edge.
- **LoadDisplacementChart** plot widget: applied force vs max displacement (accumulates across solves).
- **ErrorHeatmap** plot widget: per-element ZZ error indicator as colored overlay with pan/zoom.
- **ConvergenceChart** wired into bottom dock tab widget.
- Bottom dock QTabWidget with 6 analysis plot tabs in main window.

### Fixed
- Fixed compilation errors in `src/desktop/` components:
  - Updated `project_io.cpp` to use array indexing for element connectivity instead of struct members.
  - Replaced deprecated `BoundaryCondition` with `DirichletBC`/`NeumannBC` types.
  - Removed non-existent `theta1`/`theta2` fields from `ElementStress` serialization and usage.
  - Resolved `QPushButton`, `QCheckBox`, `QSpinBox`, `QProgressBar`, `QTextEdit` missing header inclusions.
  - Fixed `ProbeTool` const-method issue.
  - Fixed `ResultModel` syntax error (extra closing brace).
  - Corrected `SolverPanel` layout management (using member `m_mainLayout`).
  - Fixed `QTextStream` formatting in `SolverPanel` using `QLocale`.
  - Fixed `QPixmap` to `QImage` conversion in `MainWindow`.
- Configured CMake `AUTOMOC`, `AUTORCC`, `AUTOUIC` for Qt meta-object processing.
