#!/usr/bin/env python3
"""Export complete, normalized CrucibleFEA solver datasets to web/public/assets/data/."""

import json
import math
import os
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parent.parent
OUT_DIR = ROOT / "output"
WEB_DATA = ROOT / "web" / "public" / "assets" / "data"
WEB_DATA.mkdir(parents=True, exist_ok=True)


def load_json(path: Path) -> Any:
    with open(path, "r", encoding="utf-8") as f:
        return json.load(f)


def save_json(path: Path, data: Any) -> None:
    with open(path, "w", encoding="utf-8") as f:
        json.dump(data, f, separators=(",", ":"))


def extract_2d_elements(mesh: dict) -> list:
    if mesh.get("elements"):
        return mesh["elements"]
    if mesh.get("quad8_elements"):
        return mesh["quad8_elements"]
    if mesh.get("quad_elements"):
        return mesh["quad_elements"]
    if mesh.get("tri_elements"):
        return mesh["tri_elements"]
    return []


def compute_bounds(nodes: list[dict]) -> dict:
    xs = [n["x"] for n in nodes]
    ys = [n["y"] for n in nodes]
    zs = [n.get("z", 0.0) for n in nodes]
    return {
        "min": [min(xs), min(ys), min(zs)],
        "max": [max(xs), max(ys), max(zs)],
    }


def normalize_existing_datasets() -> None:
    for fname in ("cantilever_32.json", "cook_32.json"):
        p = WEB_DATA / fname
        if not p.exists():
            continue
        d = load_json(p)
        elems = d.get("elements", [])
        meta = d.get("meta", {})
        if meta.get("num_elements", 0) == 0 and elems:
            meta["num_elements"] = len(elems)
            d["meta"] = meta
            save_json(p, d)

    michell_p = WEB_DATA / "michell.json"
    if michell_p.exists():
        d = load_json(michell_p)
        if not d.get("bar_elements") and len(d.get("nodes", [])) == 3:
            d["bar_elements"] = [[0, 2], [1, 2], [0, 1]]
            save_json(michell_p, d)


def parse_stress_dict(stress_raw: Any) -> dict:
    if isinstance(stress_raw, dict):
        items = stress_raw.get("elements") or stress_raw.get("stress")
        if isinstance(items, list):
            return {
                "von_mises": [float(s.get("von_mises", s.get("vm", 0.0))) for s in items],
                "sigma_xx": [float(s.get("sigma_xx", s.get("sxx", 0.0))) for s in items],
                "sigma_yy": [float(s.get("sigma_yy", s.get("syy", 0.0))) for s in items],
                "sigma_xy": [float(s.get("sigma_xy", s.get("sxy", 0.0))) for s in items],
                "sigma_1": [float(s.get("sigma_1", 0.0)) for s in items],
                "sigma_2": [float(s.get("sigma_2", 0.0)) for s in items],
            }
        return {
            k: [float(v) for v in stress_raw.get(k, [])]
            for k in ("von_mises", "sigma_xx", "sigma_yy", "sigma_xy", "sigma_1", "sigma_2")
            if k in stress_raw
        }
    if isinstance(stress_raw, list):
        return {
            "von_mises": [float(s.get("von_mises", s.get("vm", 0.0))) for s in stress_raw],
            "sigma_xx": [float(s.get("sigma_xx", s.get("sxx", 0.0))) for s in stress_raw],
            "sigma_yy": [float(s.get("sigma_yy", s.get("syy", 0.0))) for s in stress_raw],
            "sigma_xy": [float(s.get("sigma_xy", s.get("sxy", 0.0))) for s in stress_raw],
            "sigma_1": [float(s.get("sigma_1", 0.0)) for s in stress_raw],
            "sigma_2": [float(s.get("sigma_2", 0.0)) for s in stress_raw],
        }
    return {}


def export_modal() -> None:
    sim = OUT_DIR / "modal" / "simulations"
    mesh = load_json(sim / "mesh.json")
    meta = load_json(sim / "meta.json")
    modes = load_json(sim / "modes.json")

    nodes = [{"x": n["x"], "y": n["y"], "z": n.get("z", 0.0)} for n in mesh["nodes"]]
    elements = extract_2d_elements(mesh)
    shapes = modes["mode_shapes"]

    mode_displacements = []
    for shape in shapes[:3]:
        disp = []
        for i in range(len(nodes)):
            ux = float(shape[2 * i])
            uy = float(shape[2 * i + 1])
            disp.append({"ux": ux, "uy": uy, "uz": 0.0})
        mode_displacements.append(disp)

    # Default displacement = Mode 1
    out = {
        "meta": {
            **meta,
            "case": "modal",
            "dim": 2,
            "num_nodes": len(nodes),
            "num_elements": len(elements),
            "frequencies_hz": modes["frequencies_hz"][:3],
            "analytical_eb_hz": modes["analytical_eb_hz"][:3],
        },
        "nodes": nodes,
        "elements": elements,
        "displacement": mode_displacements[0],
        "modes": [
            {
                "label": f"Mode {idx + 1}",
                "frequency_hz": float(modes["frequencies_hz"][idx]),
                "analytical_eb_hz": float(modes["analytical_eb_hz"][idx]),
                "displacement": mode_displacements[idx],
            }
            for idx in range(min(3, len(mode_displacements)))
        ],
        "bounds": compute_bounds(nodes),
    }
    save_json(WEB_DATA / "modal.json", out)


def export_2d_structural_case(case_name: str) -> None:
    sim = OUT_DIR / case_name / "simulations"
    mesh = load_json(sim / "mesh.json")
    meta = load_json(sim / "meta.json")
    disp_raw = load_json(sim / "displacement.json")
    stress_raw = load_json(sim / "stress.json")

    nodes = [{"x": n["x"], "y": n["y"], "z": n.get("z", 0.0)} for n in mesh["nodes"]]
    elements = extract_2d_elements(mesh)

    if isinstance(disp_raw, dict):
        if "nodes" in disp_raw:
            disp_list = disp_raw["nodes"]
        elif "displacement" in disp_raw:
            disp_list = disp_raw["displacement"]
        else:
            disp_list = [{"ux": 0.0, "uy": 0.0} for _ in nodes]
    elif isinstance(disp_raw, list):
        disp_list = disp_raw
    else:
        disp_list = [{"ux": 0.0, "uy": 0.0} for _ in nodes]

    displacement = [
        {"ux": float(d.get("ux", 0.0)), "uy": float(d.get("uy", 0.0)), "uz": float(d.get("uz", 0.0))}
        for d in disp_list
    ]

    stress = parse_stress_dict(stress_raw)

    out = {
        "meta": {
            **meta,
            "case": case_name,
            "dim": 2,
            "num_nodes": len(nodes),
            "num_elements": len(elements),
        },
        "nodes": nodes,
        "elements": elements,
        "displacement": displacement,
        "stress": stress,
        "bounds": compute_bounds(nodes),
    }
    save_json(WEB_DATA / f"{case_name}.json", out)


def export_thermal_cases() -> None:
    thermal_names = [
        "thermal_1d",
        "thermal_annular",
        "thermal_heat_gen",
        "thermal_fin",
        "thermal_composite",
        "thermal_stress",
    ]
    for name in thermal_names:
        sim = OUT_DIR / name / "simulations"
        mesh = load_json(sim / "mesh.json")
        meta = load_json(sim / "meta.json")
        temp_raw = load_json(sim / "temperature.json")

        nodes = [{"x": n["x"], "y": n["y"], "z": n.get("z", 0.0)} for n in mesh["nodes"]]
        elements = extract_2d_elements(mesh)
        temperature = [float(t) for t in temp_raw["temperature"]]

        out: dict[str, Any] = {
            "meta": {
                **meta,
                "case": name,
                "dim": 2,
                "num_nodes": len(nodes),
                "num_elements": len(elements),
            },
            "nodes": nodes,
            "elements": elements,
            "temperature": temperature,
            "bounds": compute_bounds(nodes),
        }

        disp_path = sim / "displacement.json"
        stress_path = sim / "stress.json"
        if disp_path.exists():
            disp_raw = load_json(disp_path)
            if isinstance(disp_raw, dict):
                disp_list = disp_raw.get("nodes") or disp_raw.get("displacement") or []
            else:
                disp_list = disp_raw
            out["displacement"] = [
                {"ux": float(d.get("ux", 0.0)), "uy": float(d.get("uy", 0.0)), "uz": float(d.get("uz", 0.0))}
                for d in disp_list
            ]
        if stress_path.exists():
            out["stress"] = parse_stress_dict(load_json(stress_path))
        save_json(WEB_DATA / f"{name}.json", out)


def export_benchmarks() -> None:
    # 1. Scaling benchmark
    scaling = load_json(OUT_DIR / "scaling" / "scaling.json")

    # 2. Nozzle radial profile (sampled cleanly to ~40 radial bins for crisp chart rendering)
    nozzle_prof = load_json(OUT_DIR / "nozzle_thermoelastic" / "simulations" / "radial_profile.json")
    node_pairs = sorted(zip(nozzle_prof["node_r"], nozzle_prof["node_T"]))
    step_n = max(1, len(node_pairs) // 45)
    sampled_temp = []
    # Exact analytical parameters from nozzle_thermoelastic simulation: r_i=0.05, r_o=0.062, T_i=900 K, T_o=350 K
    ri, ro, ti, to = 0.05, 0.062, 900.0, 350.0
    for r, T in node_pairs[::step_n]:
        T_ana = ti + (to - ti) * math.log(r / ri) / math.log(ro / ri)
        sampled_temp.append({"r_mm": round(r * 1000.0, 2), "fea_c": round(T, 2), "analytical_c": round(T_ana, 2)})

    elem_tuples = sorted(
        zip(
            nozzle_prof["elem_r"],
            nozzle_prof["sigma_theta_fea_mpa"],
            nozzle_prof["sigma_theta_ana_mpa"],
            nozzle_prof["sigma_r_fea_mpa"],
            nozzle_prof["sigma_r_ana_mpa"],
        )
    )
    step_e = max(1, len(elem_tuples) // 45)
    sampled_stress = [
        {
            "r_mm": round(r * 1000.0, 2),
            "hoop_fea": round(st_f, 2),
            "hoop_ana": round(st_a, 2),
            "radial_fea": round(sr_f, 2),
            "radial_ana": round(sr_a, 2),
        }
        for r, st_f, st_a, sr_f, sr_a in elem_tuples[::step_e]
    ]

    # 3. Nonlinear load-displacement
    nl_ld = load_json(OUT_DIR / "nonlinear" / "simulations" / "load_displacement.json")
    load_disp = [
        {
            "load_pct": round(f * 100.0, 1),
            "linear_uy": round(lu, 4),
            "nonlinear_uy": round(nu, 4),
            "nonlinear_ux": round(nx, 4),
        }
        for f, lu, nu, nx in zip(
            nl_ld["load_fraction"], nl_ld["linear_uy"], nl_ld["nonlinear_uy"], nl_ld["nonlinear_ux"]
        )
    ]

    # 4. Plate hole adaptive convergence
    adapt = load_json(OUT_DIR / "plate_hole" / "simulations" / "adapt" / "adaptive_convergence.json")

    # 5. Cantilever Q4 vs Q8 convergence (from actual output/<case>/simulations/<mesh>/meta.json)
    cantilever_conv = []
    for n in (8, 16, 32, 64):
        m4 = OUT_DIR / "cantilever" / "simulations" / str(n) / "meta.json"
        m8 = OUT_DIR / "cantilever" / "simulations" / f"{n}_q8" / "meta.json"
        if m4.exists() and m8.exists():
            d4, d8 = load_json(m4), load_json(m8)
            # Euler-Bernoulli exact tip deflection: P*L^3/(3*E*I) with P=1000, L=1.0, H=0.25, t=0.01, E=200e9 => I = 0.01*0.25^3/12 = 1.3020833e-5 => w = 1.28e-4 m (plus Timoshenko shear ~1.39e-4)
            cantilever_conv.append(
                {
                    "mesh": f"{n}x{n//4}",
                    "q4_dofs": d4["num_dofs"],
                    "q4_disp_mm": round(d4["max_displacement"] * 1000.0, 4),
                    "q8_dofs": d8["num_dofs"],
                    "q8_disp_mm": round(d8["max_displacement"] * 1000.0, 4),
                }
            )

    # 6. Cook's membrane convergence
    cook_conv = []
    for n in (8, 16, 32):
        m4 = OUT_DIR / "cook" / "simulations" / str(n) / "meta.json"
        m8 = OUT_DIR / "cook" / "simulations" / f"{n}_q8" / "meta.json"
        if m4.exists() and m8.exists():
            d4, d8 = load_json(m4), load_json(m8)
            cook_conv.append(
                {
                    "mesh": f"{n}x{n}",
                    "q4_dofs": d4["num_dofs"],
                    "q4_disp_mm": round(d4["max_displacement"], 3),
                    "q8_dofs": d8["num_dofs"],
                    "q8_disp_mm": round(d8["max_displacement"], 3),
                }
            )

    # 7. Modal frequencies
    modes = load_json(OUT_DIR / "modal" / "simulations" / "modes.json")

    benchmarks = {
        "scaling": scaling,
        "nozzle_temp_profile": sampled_temp,
        "nozzle_stress_profile": sampled_stress,
        "nonlinear_load_disp": load_disp,
        "plate_hole_adapt": adapt,
        "cantilever_conv": cantilever_conv,
        "cook_conv": cook_conv,
        "modal": {
            "frequencies_hz": modes["frequencies_hz"][:3],
            "analytical_eb_hz": modes["analytical_eb_hz"][:3],
        },
        "lug_bracket": load_json(OUT_DIR / "lug_bracket" / "simulations" / "meta.json"),
        "nozzle_meta": load_json(OUT_DIR / "nozzle_thermoelastic" / "simulations" / "meta.json"),
    }
    for extra_case in (
        "regen_chamber",
        "bipod_flexure",
        "actuator_housing",
        "cubesat_radiator",
        "grid_fin",
        "brake_rotor",
        "compliant_gripper",
        "rover_wheel",
        "suspension_upright",
    ):
        meta_p = OUT_DIR / extra_case / "simulations" / "meta.json"
        if meta_p.exists():
            benchmarks[extra_case] = load_json(meta_p)
    br_trans_p = OUT_DIR / "brake_rotor" / "simulations" / "transient_temp.json"
    if br_trans_p.exists():
        benchmarks["brake_rotor_transient"] = load_json(br_trans_p)
    save_json(WEB_DATA / "benchmarks.json", benchmarks)


def merge_3d_modes() -> None:
    for case in ("bipod_flexure", "grid_fin", "rover_wheel"):
        modes_p = OUT_DIR / case / "simulations" / "modes.json"
        web_p = WEB_DATA / f"{case}.json"
        if not modes_p.exists() or not web_p.exists():
            continue
        mdata = load_json(modes_p)
        wdata = load_json(web_p)
        n_nodes = len(wdata.get("nodes", []))
        freqs = mdata.get("frequencies_hz", [])
        shapes = mdata.get("mode_shapes", [])
        modes_out = []
        for idx, (freq, shape) in enumerate(zip(freqs[:4], shapes[:4])):
            if len(shape) < 3 * n_nodes:
                continue
            disp = [
                {
                    "ux": round(float(shape[3 * i]), 6),
                    "uy": round(float(shape[3 * i + 1]), 6),
                    "uz": round(float(shape[3 * i + 2]), 6),
                }
                for i in range(n_nodes)
            ]
            modes_out.append({
                "label": f"Mode {idx + 1}",
                "frequency_hz": round(float(freq), 2),
                "displacement": disp,
            })
        if modes_out:
            wdata["modes"] = modes_out
            save_json(web_p, wdata)


def main() -> None:
    normalize_existing_datasets()
    merge_3d_modes()
    export_modal()
    export_2d_structural_case("nonlinear")
    export_2d_structural_case("contact")
    export_thermal_cases()
    export_benchmarks()

    # Verify all JSON files
    for p in sorted(WEB_DATA.glob("*.json")):
        d = load_json(p)
        if p.name != "benchmarks.json":
            n_nodes = len(d.get("nodes", []))
            n_elems = (
                len(d.get("elements", []))
                or len(d.get("hex_elements", []))
                or len(d.get("surface_triangles", []))
                or len(d.get("bar_elements", []))
            )
            assert n_nodes > 0 and n_elems > 0, f"{p.name} has empty mesh!"
        print(f"OK {p.name:28s} ({p.stat().st_size // 1024:4d} KB)")


if __name__ == "__main__":
    main()
