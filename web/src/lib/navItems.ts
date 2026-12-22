export type NavGroup = 'Solver' | 'Case Studies' | 'Validation';
export type NavKind = 'guide' | 'section' | 'chapter';

export interface NavEntry {
  chapter: string;
  path: string;
  label: string;
  group: NavGroup;
  kind: NavKind;
  keywords: string;
  summary: string;
  domain?: string;
  material?: string;
}

export const NAV_GROUPS: NavGroup[] = ['Solver', 'Case Studies', 'Validation'];

export const NAV_ITEMS: NavEntry[] = [
  {
    chapter: '00',
    path: '/',
    label: 'Solver Product Guide',
    group: 'Solver',
    kind: 'guide',
    keywords:
      'home overview crucible solver product explanation capabilities architecture verification validation repo c++20 agent cli mcp ecosystem',
    summary:
      'What CrucibleFEA is, how the solver works, verified capabilities, repository links, and case-study gateways',
  },
  {
    chapter: 'CS',
    path: '/case-studies',
    label: 'Case Studies',
    group: 'Case Studies',
    kind: 'section',
    keywords: 'case studies index aerospace space robotics motorsport applications hardware',
    summary:
      'Index of twelve aerospace, space, robotics, and motorsport hardware studies',
  },
  {
    chapter: '01',
    path: '/lug-bracket',
    label: 'Aircraft Attachment Bracket',
    group: 'Case Studies',
    kind: 'chapter',
    keywords: '7075-t6 bearing cosine pressure t10 gmsh opencascade fos',
    summary: 'Testing how much load a 3D aluminum bracket can carry before bending',
    domain: 'Aerospace',
    material: '7075-T6 aluminum',
  },
  {
    chapter: '02',
    path: '/nozzle-thermoelastic',
    label: 'Rocket Chamber Wall (Heat + Pressure)',
    group: 'Case Studies',
    kind: 'chapter',
    keywords: 'inconel 718 nozzle thermal lame timoshenko goodier hoop stress',
    summary: 'How extreme combustion heat and pressure stretch and squeeze a rocket wall',
    domain: 'Space',
    material: 'Inconel 718',
  },
  {
    chapter: '03',
    path: '/regen-chamber',
    label: 'Actively Cooled Rocket Thrust Chamber',
    group: 'Case Studies',
    kind: 'chapter',
    keywords: 'regen cucrzr inconel bimetallic cooling channels robin thermoelastic',
    summary: 'Two-metal rocket wall cooled by freezing liquid fuel flowing through internal channels',
    domain: 'Space',
    material: 'CuCrZr liner and Inconel 718 jacket',
  },
  {
    chapter: '04',
    path: '/bipod-flexure',
    label: 'Space Telescope Bipod Mount',
    group: 'Case Studies',
    kind: 'chapter',
    keywords: 'star tracker titanium ti6al4v bipod flexure 3d modal launch thermal isolation',
    summary: 'Titanium camera mount tested for 15g rocket launch, vibration, and thermal drift',
    domain: 'Space',
    material: 'Ti-6Al-4V titanium',
  },
  {
    chapter: '05',
    path: '/actuator-housing',
    label: 'Humanoid Robot Joint Housing',
    group: 'Case Studies',
    kind: 'chapter',
    keywords: 'humanoid quadruped 7075-t6 stator torque bearing ovalization thermo-mechanical',
    summary: 'Robot limb actuator shell under motor heat, landing impact, and twisting torque',
    domain: 'Robotics',
    material: '7075-T6 aluminum',
  },
  {
    chapter: '06',
    path: '/cubesat-radiator',
    label: 'CubeSat Spacecraft Vacuum Cooler',
    group: 'Case Studies',
    kind: 'chapter',
    keywords: 'cubesat smallsat bimetallic aluminum copper radiation stefan boltzmann vacuum',
    summary: 'Two-metal satellite panel that radiates electronics heat into deep space',
    domain: 'Space',
    material: 'Aluminum and copper',
  },
  {
    chapter: '07',
    path: '/grid-fin',
    label: 'Hypersonic Titanium Grid Fin',
    group: 'Case Studies',
    kind: 'chapter',
    keywords: 'falcon 9 spacex titanium grid fin reentry aero heating modal',
    summary: 'Waffle-lattice booster fin surviving Mach 4 reentry heating and drag',
    domain: 'Aerospace',
    material: 'Ti-6Al-4V titanium',
  },
  {
    chapter: '08',
    path: '/brake-rotor',
    label: 'Supercar Vented Brake Rotor',
    group: 'Case Studies',
    kind: 'chapter',
    keywords: 'f1 automotive brake rotor transient thermal shock centrifugal spin',
    summary: '260 kW emergency braking thermal shock, cooling vanes, and 270 rad/s spin',
    domain: 'Motorsport',
    material: 'G3000 cast iron',
  },
  {
    chapter: '09',
    path: '/compliant-gripper',
    label: 'Monolithic Compliant Robot Gripper',
    group: 'Case Studies',
    kind: 'chapter',
    keywords: 'robotics compliant mechanism living hinge flexure gripper titanium',
    summary: 'Single-piece zero-gear robot gripper amplifying stroke 7.5x through flexures',
    domain: 'Robotics',
    material: 'Titanium',
  },
  {
    chapter: '10',
    path: '/rover-wheel',
    label: 'Mars Rover Titanium Flex Wheel',
    group: 'Case Studies',
    kind: 'chapter',
    keywords: 'mars rover nasa titanium spring wheel grouser rock impact modal',
    summary: 'Curved titanium spring spokes absorbing Martian rock impacts without tires',
    domain: 'Space',
    material: 'Titanium',
  },
  {
    chapter: '11',
    path: '/suspension-upright',
    label: 'Motorsport Suspension Upright',
    group: 'Case Studies',
    kind: 'chapter',
    keywords: 'automotive motorsport upright knuckle 7075-t6 bump cornering braking',
    summary: 'Machined aluminum wheel hub tested under 3g bump, cornering, and braking',
    domain: 'Motorsport',
    material: '7075-T6 aluminum',
  },
  {
    chapter: '12',
    path: '/gt-wing-fsi',
    label: 'GT Swan-Neck Rear Wing (One-Way FSI)',
    group: 'Case Studies',
    kind: 'chapter',
    keywords: 'motorsport rear wing swan neck fsi ak-vortex cfrp 6061-t6 tet10 gurney',
    summary: '4-variant GT rear wing under coupled 200 km/h AK-Vortex CFD pressure loads',
    domain: 'Motorsport',
    material: 'CFRP and 6061-T6 aluminum',
  },
  {
    chapter: 'V',
    path: '/validation',
    label: 'Validation & Verification',
    group: 'Validation',
    kind: 'section',
    keywords: 'validation verification vv benchmarks accuracy evidence product benchmarks study benchmarks',
    summary:
      'Verification evidence, product V&V benchmarks, and six study benchmark and method chapters',
  },
  {
    chapter: '13',
    path: '/modal',
    label: 'Natural Vibration & Resonance',
    group: 'Validation',
    kind: 'chapter',
    keywords: 'eigenvalue vibration natural frequency euler bernoulli subspace',
    summary: 'Finding the natural frequencies where a part shakes like a tuning fork',
  },
  {
    chapter: '14',
    path: '/nonlinear',
    label: 'Large Bending & Stiffening',
    group: 'Validation',
    kind: 'chapter',
    keywords: 'total lagrangian green strain newton raphson foreshortening',
    summary: 'Why simple straight-line math fails when flexible parts bend dramatically',
  },
  {
    chapter: '15',
    path: '/contact',
    label: 'Touching Parts & Contact',
    group: 'Validation',
    kind: 'chapter',
    keywords: 'frictionless penalty active set equilibrium reaction gap',
    summary: 'Preventing virtual 3D parts from passing through each other under pressure',
  },
  {
    chapter: '16',
    path: '/bending-adaptivity',
    label: 'Accuracy & Auto-Zooming Meshes',
    group: 'Validation',
    kind: 'chapter',
    keywords: 'cantilever cook membrane plate hole q4 q8 shear locking zz spr',
    summary: 'Comparing building-block accuracy and automatically refining around holes',
  },
  {
    chapter: '17',
    path: '/thermal-suite',
    label: 'Heat Flow Accuracy Checks',
    group: 'Validation',
    kind: 'chapter',
    keywords: 'heat conduction 1d annular fin composite heat generation thermal stress',
    summary: 'Six textbook heat-transfer tests verifying conduction, cooling, and thermal bending',
  },
  {
    chapter: '18',
    path: '/verification',
    label: 'Full Report Card, Speed & Math',
    group: 'Validation',
    kind: 'chapter',
    keywords: 'patch test michell lbracket 3d h8 eigen ldlt openmp cg theory katex',
    summary: 'All 20 accuracy benchmarks, solver speed scaling, and core equations',
  },
];

export const CASE_STUDY_ITEMS = NAV_ITEMS.filter(
  (item) => item.group === 'Case Studies' && item.kind === 'chapter'
);

export const VALIDATION_ITEMS = NAV_ITEMS.filter(
  (item) => item.group === 'Validation' && item.kind === 'chapter'
);

export const navReference = (item: NavEntry): string =>
  item.kind === 'section' ? item.label : `${item.chapter}. ${item.label}`;
