export interface Node3D {
  x: number;
  y: number;
  z?: number;
}

export interface Disp3D {
  ux: number;
  uy: number;
  uz?: number;
}

export type Element2D =
  | number[]
  | {
      n0: number;
      n1: number;
      n2: number;
      n3?: number;
      nodes?: number[];
    };

export type HexElement3D =
  | number[]
  | {
      n0: number;
      n1: number;
      n2: number;
      n3: number;
      n4: number;
      n5: number;
      n6: number;
      n7: number;
      nodes?: number[];
    };

export interface ModalShapeEntry {
  label: string;
  frequency_hz: number;
  analytical_eb_hz?: number;
  displacement: Disp3D[];
}

export interface FeaDataset {
  meta: Record<string, unknown>;
  nodes: Node3D[];
  elements?: Element2D[];
  hex_elements?: HexElement3D[];
  surface_triangles?: number[][];
  bar_elements?: number[][];
  displacement?: Disp3D[];
  modes?: ModalShapeEntry[];
  temperature?: number[];
  stress?: {
    von_mises?: number[];
    sigma_xx?: number[];
    sigma_yy?: number[];
    sigma_xy?: number[];
    sigma_1?: number[];
    sigma_2?: number[];
  };
  nodalStress?: {
    von_mises?: number[];
    sigma_1?: number[];
    sigma_2?: number[];
  };
  boundary?: {
    dirichlet?: Array<{ node: number; dof: number; value: number }>;
    neumann?: Array<{ node: number; dof: number; value: number }>;
  };
  bounds?: {
    min: [number, number, number];
    max: [number, number, number];
  };
}

export type FieldKey =
  | 'von_mises'
  | 'displacement'
  | 'temperature'
  | 'sigma_xx'
  | 'sigma_yy'
  | 'sigma_1'
  | 'mode_0'
  | 'mode_1'
  | 'mode_2';

export interface BenchmarksData {
  scaling: {
    cases: Array<{
      label: string;
      nx: number;
      ny: number;
      nz: number;
      nodes: number;
      dofs: number;
      elements: number;
      ldlt_total_ms: number;
      ldlt_solve_ms: number;
      cg_total_ms: number;
      cg_solve_ms: number;
      cg_iters: number;
    }>;
  };
  nozzle_temp_profile: Array<{
    r_mm: number;
    fea_c: number;
    analytical_c: number;
  }>;
  nozzle_stress_profile: Array<{
    r_mm: number;
    hoop_fea: number;
    hoop_ana: number;
    radial_fea: number;
    radial_ana: number;
  }>;
  nonlinear_load_disp: Array<{
    load_pct: number;
    linear_uy: number;
    nonlinear_uy: number;
    nonlinear_ux: number;
  }>;
  plate_hole_adapt: {
    case: string;
    uniform: Array<{ nx: number; scf: number; nodes: number }>;
    adaptive: Array<{ iteration: number; scf: number; nodes: number }>;
  };
  cantilever_conv: Array<{
    mesh: string;
    q4_dofs: number;
    q4_disp_mm: number;
    q8_dofs: number;
    q8_disp_mm: number;
  }>;
  cook_conv: Array<{
    mesh: string;
    q4_dofs: number;
    q4_disp_mm: number;
    q8_dofs: number;
    q8_disp_mm: number;
  }>;
  modal: {
    frequencies_hz: number[];
    analytical_eb_hz: number[];
  };
  lug_bracket: Record<string, number | string>;
  nozzle_meta: Record<string, number | string>;
  regen_chamber?: Record<string, number | string>;
  bipod_flexure?: Record<string, number | string | number[]>;
  actuator_housing?: Record<string, number | string>;
  cubesat_radiator?: Record<string, number | string>;
  grid_fin?: Record<string, number | string | number[]>;
  brake_rotor?: Record<string, number | string>;
  brake_rotor_transient?: {
    times_s: number[];
    track_max_c: number[];
    hat_avg_c: number[];
  };
  compliant_gripper?: Record<string, number | string>;
  rover_wheel?: Record<string, number | string | number[]>;
  suspension_upright?: Record<string, number | string>;
}

export function formatEngineeringValue(val: number, unit: string): string {
  if (!Number.isFinite(val)) return '0';
  const abs = Math.abs(val);
  if (unit === 'Pa') {
    if (abs >= 1e9) return `${(val / 1e9).toFixed(2)} GPa`;
    if (abs >= 1e6) return `${(val / 1e6).toFixed(2)} MPa`;
    if (abs >= 1e3) return `${(val / 1e3).toFixed(2)} kPa`;
    return `${val.toFixed(1)} Pa`;
  }
  if (unit === 'm') {
    if (abs > 0 && abs < 1e-3) return `${(val * 1e6).toFixed(1)} um`;
    if (abs > 0 && abs < 0.2) return `${(val * 1e3).toFixed(3)} mm`;
    return `${val.toFixed(4)} m`;
  }
  if (unit === 'C' || unit === 'K') {
    return `${val.toFixed(1)} ${unit}`;
  }
  return val.toFixed(3);
}
