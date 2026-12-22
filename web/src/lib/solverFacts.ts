export interface AnalysisFamily {
  family: string;
  computes: string;
  useCase: string;
  evidence: string;
  evidencePath?: string;
}

export const PRODUCT_ANALYSIS_FAMILIES: AnalysisFamily[] = [
  {
    family: 'Static',
    computes: 'Linear 2D and 3D displacement, strain, stress, and reaction balance',
    useCase: 'Brackets, mounts, uprights, and pressure or traction loaded structures',
    evidence: 'Chapters 01, 11, 12 and product V&V',
    evidencePath: '/lug-bracket',
  },
  {
    family: 'Modal',
    computes: 'Natural frequencies and mode shapes from the generalized eigenvalue problem',
    useCase: 'Launch vibration, resonance, and flutter screening',
    evidence: 'Chapter 13 and product V&V',
    evidencePath: '/modal',
  },
  {
    family: 'Thermal',
    computes: 'Steady heat conduction, convection, radiation, and internal heat generation',
    useCase: 'Cooling panels, fins, chambers, and radiators',
    evidence: 'Chapters 02, 06, 17 and product V&V',
    evidencePath: '/thermal-suite',
  },
  {
    family: 'Thermoelastic',
    computes: 'Thermal expansion, thermal stress, and coupled heat to stress response',
    useCase: 'Cooled rocket walls, brake rotors, and bimetallic structures',
    evidence: 'Chapters 02, 03, 08 and product V&V',
    evidencePath: '/nozzle-thermoelastic',
  },
  {
    family: 'Buckling',
    computes: 'Critical load factors for linear buckling of slender and thin-walled parts',
    useCase: 'Compression members and thin shells',
    evidence: 'Product V&V benchmark',
  },
  {
    family: 'Plasticity',
    computes: 'Small-strain plasticity and equivalent plastic strain beyond yield',
    useCase: 'Overload and permanent deformation checks',
    evidence: 'Product V&V benchmark',
  },
  {
    family: 'Contact',
    computes: 'Frictionless penalty contact with active-set gap enforcement',
    useCase: 'Press fits, landing impact, and touching surfaces',
    evidence: 'Chapter 15 and product V&V',
    evidencePath: '/contact',
  },
];

export interface VvBenchmark {
  id: string;
  analysis: string;
  metric: string;
  measured: string;
  tolerance: string;
}

export const PRODUCT_VV_BENCHMARKS: VvBenchmark[] = [
  {
    id: 'static_q4_patch_constant_strain',
    analysis: 'Static',
    metric: 'max_relative_sigma_xx_error',
    measured: '2.05%',
    tolerance: '5.0%',
  },
  {
    id: 'static_t10_cantilever_bending',
    analysis: 'Static (3D T10)',
    metric: 'relative_tip_deflection_error',
    measured: '0.133%',
    tolerance: '5.0%',
  },
  {
    id: 'modal_q4_slender_cantilever',
    analysis: 'Modal',
    metric: 'relative_first_frequency_error',
    measured: '1.28%',
    tolerance: '10.0%',
  },
  {
    id: 'thermal_q4_linear_gradient',
    analysis: 'Thermal',
    metric: 'max_abs_temperature_error_K',
    measured: '3.98e-13 K',
    tolerance: '1e-4 K',
  },
  {
    id: 'static_reaction_balance',
    analysis: 'Static',
    metric: 'relative_reaction_balance_error',
    measured: '2.88e-13',
    tolerance: '1e-6',
  },
  {
    id: 'convergence_gci_synthetic',
    analysis: 'Static',
    metric: 'max_gci_function_error',
    measured: '5.11e-13',
    tolerance: '1e-4',
  },
  {
    id: 'thermoelastic_q4_constrained_bar',
    analysis: 'Thermoelastic',
    metric: 'relative_axial_thermal_stress_error',
    measured: '4.97e-16',
    tolerance: '0.1%',
  },
  {
    id: 'buckling_q4_euler_column',
    analysis: 'Buckling',
    metric: 'relative_critical_load_error',
    measured: '0.785%',
    tolerance: '10.0%',
  },
  {
    id: 'plasticity_t10_uniaxial_yield',
    analysis: 'Plasticity',
    metric: 'max_eq_plastic_strain',
    measured: '0.01752',
    tolerance: '> 0',
  },
  {
    id: 'contact_q4_rigid_stop',
    analysis: 'Contact',
    metric: 'max_penetration_m',
    measured: '2.49e-5 m',
    tolerance: '1e-4 m',
  },
];

export const PRODUCT_MANDATORY_CHECKS: string[] = [
  'Residual',
  'Equilibrium',
  'Reaction balance',
  'Energy balance',
  'Stress sanity',
  'Solver convergence',
];

export interface ExitCodeRow {
  code: string;
  meaning: string;
  behavior: string;
}

export const PRODUCT_EXIT_CODES: ExitCodeRow[] = [
  {
    code: '0',
    meaning: 'ok',
    behavior: 'Completed with verified, converged, or usable_with_caveats',
  },
  {
    code: '2',
    meaning: 'usage_error',
    behavior: 'Invalid CLI flags or missing arguments',
  },
  {
    code: '3',
    meaning: 'schema_error',
    behavior: 'Unknown job keys, bad types, or missing required fields',
  },
  {
    code: '4',
    meaning: 'validation_error',
    behavior: 'Invalid mesh, missing boundary condition sets, or exchange projection distance exceeded',
  },
  {
    code: '5',
    meaning: 'resource_error',
    behavior: 'Over memory or thread budget without an explicit override',
  },
  {
    code: '6',
    meaning: 'solver_error',
    behavior: 'Singular system or non-convergence',
  },
  {
    code: '7',
    meaning: 'io_error',
    behavior: 'Missing mesh or job file, or output directory conflict',
  },
  {
    code: '8',
    meaning: 'verification_failed',
    behavior: 'Fail-closed mandatory check failure: no plots and no verified claim',
  },
];

export interface ValidationChapterFocus {
  path: string;
  focus: string;
}

export const VALIDATION_CHAPTER_FOCUS: ValidationChapterFocus[] = [
  {
    path: '/modal',
    focus: 'Generalized eigenvalue problem, Euler-Bernoulli beam comparison, and mode shapes',
  },
  {
    path: '/nonlinear',
    focus: 'Total Lagrangian strain, Newton-Raphson stepping, and geometric stiffening',
  },
  {
    path: '/contact',
    focus: 'Frictionless penalty gap enforcement, active set, and reaction balance',
  },
  {
    path: '/bending-adaptivity',
    focus: 'Q4 shear locking, Q8 bending, Cook membrane, Kirsch stress, and Zienkiewicz-Zhu mesh adaptivity',
  },
  {
    path: '/thermal-suite',
    focus: 'Six closed-form heat conduction, convection, fin, composite, and thermal stress tests',
  },
  {
    path: '/verification',
    focus: '20-benchmark scorecard, direct versus OpenMP PCG scaling, and core equations',
  },
];
