export interface NavEntry {
  path: string;
  label: string;
  group: 'Overview' | 'Flagship 3D' | 'Multiphysics' | 'Bending & Thermal' | 'Verification & Theory';
  keywords: string;
  summary: string;
}

export const NAV_ITEMS: NavEntry[] = [
  {
    path: '/',
    label: 'Overview',
    group: 'Overview',
    keywords: 'home landing summary capabilities hero lug',
    summary: 'Executive overview, live 3D Lug hero, and curated V&V scorecard',
  },
  {
    path: '/lug-bracket',
    label: '3D Lug Bracket',
    group: 'Flagship 3D',
    keywords: '7075-t6 bearing cosine pressure t10 gmsh opencascade fos',
    summary: '3D T10 aerospace clevis lug under 15 kN bearing load',
  },
  {
    path: '/nozzle-thermoelastic',
    label: '3D Rocket Chamber',
    group: 'Flagship 3D',
    keywords: 'inconel 718 nozzle thermal lame timoshenko goodier hoop stress',
    summary: 'Coupled 3D T10 thermoelasticity validated against Lame + Timoshenko',
  },
  {
    path: '/modal',
    label: 'Modal Analysis',
    group: 'Multiphysics',
    keywords: 'eigenvalue vibration natural frequency euler bernoulli subspace',
    summary: 'Consistent mass subspace iteration and bending mode shapes',
  },
  {
    path: '/nonlinear',
    label: 'Geometric Nonlinearity',
    group: 'Multiphysics',
    keywords: 'total lagrangian green strain newton raphson foreshortening',
    summary: 'Total Lagrangian large deflection and axial foreshortening',
  },
  {
    path: '/contact',
    label: 'Contact Mechanics',
    group: 'Multiphysics',
    keywords: 'frictionless penalty active set equilibrium reaction gap',
    summary: 'Frictionless active-set / penalty contact equilibrium',
  },
  {
    path: '/bending-adaptivity',
    label: 'Bending & Adaptivity',
    group: 'Bending & Thermal',
    keywords: 'cantilever cook membrane plate hole q4 q8 shear locking zz spr',
    summary: 'Q4 vs Q8 shear locking, Cook membrane, and ZZ adaptive refinement',
  },
  {
    path: '/thermal-suite',
    label: 'Thermal V&V Suite',
    group: 'Bending & Thermal',
    keywords: 'heat conduction 1d annular fin composite heat generation thermal stress',
    summary: '6 steady-state thermal and thermoelastic analytical benchmarks',
  },
  {
    path: '/verification',
    label: 'V&V Matrix & Scaling',
    group: 'Verification & Theory',
    keywords: 'patch test michell lbracket 3d h8 eigen ldlt openmp cg theory katex',
    summary: 'All 20 benchmarks, Eigen vs OpenMP scaling, and FEA theory',
  },
];
