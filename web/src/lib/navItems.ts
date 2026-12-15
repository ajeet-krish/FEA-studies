export interface NavEntry {
  chapter: string;
  path: string;
  label: string;
  group: 'Introduction' | 'Case Studies' | 'Nonlinear & Modal Mechanics' | 'Benchmarks & Verification';
  keywords: string;
  summary: string;
}

export const NAV_ITEMS: NavEntry[] = [
  {
    chapter: '00',
    path: '/',
    label: 'Overview & How It Works',
    group: 'Introduction',
    keywords: 'home overview motivation architecture design process',
    summary: 'What finite element simulation is, how CrucibleFEA works, and project goals',
  },
  {
    chapter: '01',
    path: '/lug-bracket',
    label: 'Aircraft Attachment Bracket',
    group: 'Case Studies',
    keywords: '7075-t6 bearing cosine pressure t10 gmsh opencascade fos',
    summary: 'Testing how much load a 3D aluminum bracket can carry before bending',
  },
  {
    chapter: '02',
    path: '/nozzle-thermoelastic',
    label: 'Rocket Chamber Wall (Heat + Pressure)',
    group: 'Case Studies',
    keywords: 'inconel 718 nozzle thermal lame timoshenko goodier hoop stress',
    summary: 'How extreme combustion heat and pressure stretch and squeeze a rocket wall',
  },
  {
    chapter: '03',
    path: '/regen-chamber',
    label: 'Actively Cooled Rocket Thrust Chamber',
    group: 'Case Studies',
    keywords: 'regen cucrzr inconel bimetallic cooling channels robin thermoelastic',
    summary: 'Two-metal rocket wall cooled by freezing liquid fuel flowing through internal channels',
  },
  {
    chapter: '04',
    path: '/bipod-flexure',
    label: 'Space Telescope Bipod Mount',
    group: 'Case Studies',
    keywords: 'star tracker titanium ti6al4v bipod flexure 3d modal launch thermal isolation',
    summary: 'Titanium camera mount tested for 15g rocket launch, vibration, and thermal drift',
  },
  {
    chapter: '05',
    path: '/actuator-housing',
    label: 'Humanoid Robot Joint Housing',
    group: 'Case Studies',
    keywords: 'humanoid quadruped 7075-t6 stator torque bearing ovalization thermo-mechanical',
    summary: 'Robot limb actuator shell under motor heat, landing impact, and twisting torque',
  },
  {
    chapter: '06',
    path: '/cubesat-radiator',
    label: 'CubeSat Spacecraft Vacuum Cooler',
    group: 'Case Studies',
    keywords: 'cubesat smallsat bimetallic aluminum copper radiation stefan boltzmann vacuum',
    summary: 'Two-metal satellite panel that radiates electronics heat into deep space',
  },
  {
    chapter: '07',
    path: '/modal',
    label: 'Natural Vibration & Resonance',
    group: 'Nonlinear & Modal Mechanics',
    keywords: 'eigenvalue vibration natural frequency euler bernoulli subspace',
    summary: 'Finding the natural frequencies where a part shakes like a tuning fork',
  },
  {
    chapter: '08',
    path: '/nonlinear',
    label: 'Large Bending & Stiffening',
    group: 'Nonlinear & Modal Mechanics',
    keywords: 'total lagrangian green strain newton raphson foreshortening',
    summary: 'Why simple straight-line math fails when flexible parts bend dramatically',
  },
  {
    chapter: '09',
    path: '/contact',
    label: 'Touching Parts & Contact',
    group: 'Nonlinear & Modal Mechanics',
    keywords: 'frictionless penalty active set equilibrium reaction gap',
    summary: 'Preventing virtual 3D parts from passing through each other under pressure',
  },
  {
    chapter: '10',
    path: '/bending-adaptivity',
    label: 'Accuracy & Auto-Zooming Meshes',
    group: 'Benchmarks & Verification',
    keywords: 'cantilever cook membrane plate hole q4 q8 shear locking zz spr',
    summary: 'Comparing building-block accuracy and automatically refining around holes',
  },
  {
    chapter: '11',
    path: '/thermal-suite',
    label: 'Heat Flow Accuracy Checks',
    group: 'Benchmarks & Verification',
    keywords: 'heat conduction 1d annular fin composite heat generation thermal stress',
    summary: 'Six textbook heat-transfer tests verifying conduction, cooling, and thermal bending',
  },
  {
    chapter: '12',
    path: '/verification',
    label: 'Full Report Card, Speed & Math',
    group: 'Benchmarks & Verification',
    keywords: 'patch test michell lbracket 3d h8 eigen ldlt openmp cg theory katex',
    summary: 'All 20 accuracy benchmarks, solver speed scaling, and core equations',
  },
];
