export interface NavEntry {
  chapter: string;
  path: string;
  label: string;
  group: 'Introduction' | '3D Aerospace Studies' | 'Nonlinear & Modal Mechanics' | 'Benchmarks & Verification';
  keywords: string;
  summary: string;
}

export const NAV_ITEMS: NavEntry[] = [
  {
    chapter: '00',
    path: '/',
    label: 'Overview & Design Philosophy',
    group: 'Introduction',
    keywords: 'home overview motivation architecture design process',
    summary: 'Solver motivation, architecture, and verification philosophy',
  },
  {
    chapter: '01',
    path: '/lug-bracket',
    label: '3D Aerospace Clevis Lug Bracket',
    group: '3D Aerospace Studies',
    keywords: '7075-t6 bearing cosine pressure t10 gmsh opencascade fos',
    summary: 'Quadratic T10 tetrahedra under 15 kN cosine bearing pressure',
  },
  {
    chapter: '02',
    path: '/nozzle-thermoelastic',
    label: '3D Rocket Chamber Thermoelasticity',
    group: '3D Aerospace Studies',
    keywords: 'inconel 718 nozzle thermal lame timoshenko goodier hoop stress',
    summary: 'Coupled 3D conduction and pressure vs Lame and Timoshenko-Goodier',
  },
  {
    chapter: '03',
    path: '/regen-chamber',
    label: '3D Regen-Cooled Rocket Chamber Sector',
    group: '3D Aerospace Studies',
    keywords: 'regen cucrzr inconel bimetallic cooling channels robin thermoelastic',
    summary: 'Bimetallic CuCrZr/Inconel 718 chamber sector with cryogenic coolant channels',
  },
  {
    chapter: '04',
    path: '/bipod-flexure',
    label: 'Spacecraft Bipod Flexure Mount',
    group: '3D Aerospace Studies',
    keywords: 'star tracker titanium ti6al4v bipod flexure 3d modal launch thermal isolation',
    summary: 'Ti-6Al-4V optical payload mount: 15g launch, 3D modal, and thermal isolation',
  },
  {
    chapter: '05',
    path: '/actuator-housing',
    label: 'Robotics Actuator Output Housing',
    group: '3D Aerospace Studies',
    keywords: 'humanoid quadruped 7075-t6 stator torque bearing ovalization thermo-mechanical',
    summary: '7075-T6 joint housing under 85 W stator heat, 4.5 kN radial load, and 120 Nm torque',
  },
  {
    chapter: '06',
    path: '/cubesat-radiator',
    label: 'CubeSat Avionics Vacuum Radiator',
    group: '3D Aerospace Studies',
    keywords: 'cubesat smallsat bimetallic aluminum copper radiation stefan boltzmann vacuum',
    summary: 'Bimetallic Al/Cu cold-plate with nonlinear deep-space radiative cooling',
  },
  {
    chapter: '07',
    path: '/modal',
    label: 'Structural Modal Analysis',
    group: 'Nonlinear & Modal Mechanics',
    keywords: 'eigenvalue vibration natural frequency euler bernoulli subspace',
    summary: 'Consistent mass subspace iteration for bending modes 1 to 3',
  },
  {
    chapter: '08',
    path: '/nonlinear',
    label: 'Geometric Nonlinearity',
    group: 'Nonlinear & Modal Mechanics',
    keywords: 'total lagrangian green strain newton raphson foreshortening',
    summary: 'Total Lagrangian large deflection and axial foreshortening',
  },
  {
    chapter: '09',
    path: '/contact',
    label: 'Frictionless Contact Mechanics',
    group: 'Nonlinear & Modal Mechanics',
    keywords: 'frictionless penalty active set equilibrium reaction gap',
    summary: 'Active-set normal penalty enforcement and equilibrium verification',
  },
  {
    chapter: '10',
    path: '/bending-adaptivity',
    label: '2D Bending, Shear Locking & Adaptivity',
    group: 'Benchmarks & Verification',
    keywords: 'cantilever cook membrane plate hole q4 q8 shear locking zz spr',
    summary: 'Q4 vs Q8 convergence, Cook membrane, and Zienkiewicz-Zhu h-refinement',
  },
  {
    chapter: '11',
    path: '/thermal-suite',
    label: 'Thermal & Thermoelastic V&V Suite',
    group: 'Benchmarks & Verification',
    keywords: 'heat conduction 1d annular fin composite heat generation thermal stress',
    summary: 'Six steady-state conduction, convection, and thermal bending benchmarks',
  },
  {
    chapter: '12',
    path: '/verification',
    label: 'V&V Matrix, Scaling & Formulations',
    group: 'Benchmarks & Verification',
    keywords: 'patch test michell lbracket 3d h8 eigen ldlt openmp cg theory katex',
    summary: 'Complete 20-benchmark verification matrix, solver scaling, and theory',
  },
];
