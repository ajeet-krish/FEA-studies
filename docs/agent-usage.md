# CrucibleFEA agent usage

CrucibleFEA exposes a small, versioned JSON contract so a coding agent can run
finite element jobs without reading solver logs or parsing mesh arrays.

Everything on stdout is compact JSON. Solver logs go to `logs/solver.log` inside
the run directory. `--pretty` is available for humans but costs more tokens.

## Contract at a glance

- Schema version: `1` (`schema_version` in every job and result)
- Units: SI only. m, kg, s, N, Pa, K, W/m2K. Jobs with `"units": "mm"` are rejected.
- Mesh inputs: Gmsh ASCII v4.x `.msh` (T3 in 2D, T4, H8, T10) and 2D quad `.json`
- Analyses: `static`, `modal`, `thermal`
- Output: `runs/<name>/` next to the job file by default, or `output_dir`.
  Writes are staged in a hidden sibling directory and renamed into place.
  Existing output directories are never replaced unless `overwrite` is true or
  `--overwrite` is passed.

## Workflow for an agent

1. Learn the tool in one call:

   ```sh
   build/crucible capabilities
   ```

2. Inspect a mesh before writing a job:

   ```sh
   build/crucible inspect path/to/mesh.msh
   ```

   The reply lists nodes, elements by type, DOFs, bounding box and the physical
   set names with counts. Use those set names in boundary conditions.

3. Write a job JSON next to the mesh (or reference it with a relative path) and
   validate it:

   ```sh
   build/crucible validate my_job.json
   ```

4. Check cost and budget before running:

   ```sh
   build/crucible plan my_job.json
   ```

   `plan` returns estimated peak memory, recommended solver and
   `budget.verdict` (`fits`, `over_budget`, `over_budget_forced`).

5. Run, then read the manifest:

   ```sh
   build/crucible run my_job.json
   build/crucible result runs/<name> --summary
   ```

   `run` prints the same manifest that is written to `result.json`.

## Minimal job

```json
{
  "schema_version": 1,
  "name": "bracket_static",
  "mesh": "bracket.msh",
  "units": "SI",
  "analysis": "static",
  "material": { "E": 7.17e10, "nu": 0.33, "rho": 2810, "thickness": 0.016 },
  "boundary_conditions": [
    { "type": "constraint", "set": "fixed_base" },
    { "type": "force", "set": "pin_bore", "components": [0, -1000, 0] }
  ],
  "resources": { "profile": "balanced" }
}
```

Unknown properties are schema errors, which catches typos early. See
`schema/job-v1.schema.json` for the complete field list.

## Boundary conditions

Selectors: exactly one of `set` (physical group name), `nodes` (explicit 0-based
node indices), or `"all": true`.

| type | analysis | fields | notes |
|---|---|---|---|
| `constraint` | static, modal | `dofs` optional, `value` default 0 | Dirichlet displacement |
| `force` | static | `components` array, length = mesh dimension | Nodal force in N per node |
| `pressure` | static | `value` Pa | 3D triangular surface set, inward normal |
| `traction` | static | `value` as 3-entry vector Pa | 3D triangular surface set |
| `temperature` | thermal | `value` K | Dirichlet temperature |
| `heat_flux` | thermal 2D | `value` W per node | Nodal heat flux |
| `surface_flux` | thermal 3D | `value` W/m2 | 3D surface set, positive into domain |
| `convection` | thermal 3D | `h` W/m2K, `T_inf` K | 3D surface set |

Modal jobs accept constraints only. 2D meshes support `force` only for loads.
`volume_materials` maps Gmsh volume set names to material overrides (T10 only).

## Resources and safety

| profile | threads (this machine) | memory | default timeout |
|---|---|---|---|
| `eco` | 2 | 2048 MB | 300 s |
| `balanced` | 5 | 4096 MB | 600 s |
| `max` | 8 | 8192 MB | 1200 s |

Threads are capped to the hardware thread count. `plan` and `run` reject jobs
whose estimated peak memory exceeds the job budget before allocating. Use
`resources.force: true` or `--force-budget` only for an intentional overrun.
The runtime also enforces the wall deadline and memory budget during CG
iterations and checks cancellations. Ctrl-C or cancellation stops a solve with
exit code 5.

CLI overrides for `plan` and `run`: `--profile`, `--threads`, `--memory-mb`,
`--timeout-s`, `--out DIR`, `--overwrite`, `--force-budget`.

## Batch runs

`crucible batch manifest.json` runs one child process per job, caps the sum of
running worker threads and estimated memory, lowers child priority, samples
child RSS every 100 ms and terminates children over budget or timeout.

```json
{
  "schema_version": 1,
  "resources": { "profile": "balanced", "threads": 5, "memory_mb": 8192 },
  "jobs": [
    { "job": "jobs/a.json", "output_dir": "../output/a" },
    { "job": "jobs/b.json", "output_dir": "../output/b" }
  ]
}
```

Stdout is JSON lines: `job_started`, `job_finished`, then one `batch_finished`
summary line that lists every job outcome. A failing job does not stop the
others. The exit code is 0 only when all jobs succeed.

## Exit codes

| code | meaning |
|---|---|
| 0 | ok |
| 1 | batch completed with failed jobs |
| 2 | CLI usage error |
| 3 | schema or JSON syntax error |
| 4 | validation error (unknown set, unsupported element, bad job semantics) |
| 5 | resource error (memory budget, timeout, cancelled) |
| 6 | solver error (non-convergence, singular matrix) |
| 7 | IO error (missing file, output exists) |

Errors are `{"status":"error","error":{"code","message","field","hint"}}`.
The `hint` names the next action, for example available physical sets or the
valid bounds for a field.

## Reading results

`result.json` keys for engineering values carry units in their names:
`max_displacement_m`, `max_von_mises_pa`, `min_temperature_k`,
`max_temperature_k`, `frequencies_hz`. Field files listed in `outputs` are
relative to the run directory. `logs/solver.log` holds solver console output.

## Current limits

- Units are assumed SI; convert millimetre CAD or material values first.
- 2D thermal is Q4 only; 3D thermal is T10 only; modal is Q4/T4/T10 only.
- Unsupported Gmsh element types are skipped by the loader. Use `inspect` and
  check `elements` and `warnings`.
- `pressure`/`traction` need triangular boundary faces from T4/T10 meshes.
- No GPU compute, no WASM, no in-process concurrent solves.
