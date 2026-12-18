---
name: crucible-fea
description: Run bounded finite element simulations with the CrucibleFEA CLI. Use for static, modal or thermal analysis on Gmsh .msh or 2D quad meshes, including batch runs under CPU and memory budgets.
---

# CrucibleFEA

Use the built CLI at `build/crucible`. Do not call solver nodes directly.

## Contract essentials

- All inputs are SI. Reject millimetre values before running.
- Workflow: `capabilities` -> `inspect <mesh>` -> write `job.json` ->
  `validate` -> `plan` -> `run` -> `result <run_dir> --summary`.
- All commands print compact JSON. Add `--pretty` only for humans.
- Solver logs are written to `<run_dir>/logs/solver.log`, never stdout.
- `run` refuses to overwrite an existing output directory unless
  `overwrite: true` or `--overwrite`.
- Default jobs use the balanced profile: half the hardware threads, 4096 MB
  memory, 600 s timeout. Keep these defaults unless the user asks otherwise.

## Fast path

```sh
build/crucible capabilities
build/crucible inspect path/to/mesh.msh
build/crucible validate path/to/job.json
build/crucible plan path/to/job.json
build/crucible run path/to/job.json
build/crucible result path/to/runs/<name> --summary
```

Boundary condition selectors use physical group names listed by `inspect`.
For 3D T10 meshes, pressure and traction use triangular surface sets.
For 2D meshes use `force`; for thermal use `temperature`, `heat_flux` (2D) or
`surface_flux`/`convection` (3D).

## Batch

```sh
build/crucible batch manifest.json
```

The last stdout line is a JSON summary with every job outcome. A failing job
does not stop the rest. Total threads and estimated memory across running
children are capped by the manifest `resources` block.

## Errors

| exit | code | action |
|---|---|---|
| 2 | `usage_error` | fix CLI arguments |
| 3 | `schema_error` | fix JSON syntax, unknown keys or wrong types |
| 4 | `validation_error` | use the hint: available sets, supported elements, analysis limits |
| 5 | `resource_error` | lower mesh size, use `cg`/`ic0`, raise budget, or set `force` only if intentional |
| 6 | `solver_error` | check constraints, material, mesh quality, CG convergence |
| 7 | `io_error` | fix paths or choose a new output directory |

Read `error.field`, `error.message` and `error.hint`. Do not guess set names or
field names; `capabilities` and the schema files in `schema/` are authoritative.
Full reference: `docs/agent-usage.md`.
