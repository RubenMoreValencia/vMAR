"""EQ-F4 reproducible parameter study, native C23 integrator + observables.

Emits source-independent mathematical data for the base-R RStudio oracle.
It does not use an ML loss as physical energy or inject a clinical model.
"""

from __future__ import annotations

import argparse
import csv
import hashlib
import json
from pathlib import Path

from vmar_equdif import AppliedCase, NativeLibrary, simulate_case

ROOT=Path(__file__).resolve().parents[2]
STATE_FIELDS=("case_id","family","step_index","x","y","dy","energy",
              "exact_y","absolute_exact_error","work_in","dissipation",
              "energy_balance_residual")
SUMMARY_FIELDS=("case_id","family","omega","zeta","amplitude",
                "x0","x1","steps","field_evaluations_integration",
                "field_evaluations_reporting","final_y","final_dy",
                "initial_energy","final_energy","max_exact_error",
                "energy_nonincreasing","max_positive_energy_increase",
                "max_abs_balance_residual","mesh_difference_final")


def parse_bank() -> list[AppliedCase]:
    with (ROOT/"cases"/"EQ_F4_APPLIED.csv").open(newline="",encoding="utf-8") as f:
        raw=list(csv.DictReader(f))
    return [AppliedCase(
        r["case_id"],r["family"],float(r["omega"]),float(r["zeta"]),
        float(r["amplitude"]),float(r["x0"]),float(r["x1"]),
        int(r["steps"]),float(r["y0"]),float(r["dy0"])
    ) for r in raw]


def _write_csv(path: Path, fields: tuple[str,...], rows: list[dict]) -> None:
    with path.open("w",newline="",encoding="utf-8") as f:
        w=csv.DictWriter(f,fieldnames=fields)
        w.writeheader()
        w.writerows(rows)


def main() -> None:
    parser=argparse.ArgumentParser()
    parser.add_argument("--out-dir",default="evidencia/EQ_F4")
    args=parser.parse_args()
    out=Path(args.out_dir)
    out.mkdir(parents=True,exist_ok=True)
    engine=NativeLibrary()
    cases=parse_bank()
    states=[]
    summaries=[]
    for case in cases:
        run=simulate_case(engine,case)
        refined=simulate_case(engine,case,refine=2)
        ss=run.states
        max_err=max((abs(s.y-s.exact_y) for s in ss if s.exact_y is not None),
                    default=None)
        increases=[b.energy-a.energy for a,b in zip(ss,ss[1:])]
        max_increase=max((0.0,*increases))
        max_balance=max(abs(s.energy_balance_residual) for s in ss)
        mesh_diff=abs(ss[-1].y-refined.states[-1].y)
        if case.family=="oscillator":
            if max_err is None or max_err>1e-7 or max_increase>1e-11:
                raise AssertionError(f"oscillator invariant mismatch: {case.case_id}")
        if max_balance>1e-4 or mesh_diff>1e-7:
            raise AssertionError(f"balance/refinement mismatch: {case.case_id}")
        for s in ss:
            states.append({
                "case_id":case.case_id,"family":case.family,
                "step_index":s.step_index,"x":format(s.x,".17g"),
                "y":format(s.y,".17g"),"dy":format(s.dy,".17g"),
                "energy":format(s.energy,".17g"),
                "exact_y":format(s.exact_y,".17g") if s.exact_y is not None else "",
                "absolute_exact_error":format(abs(s.y-s.exact_y),".17g")
                    if s.exact_y is not None else "",
                "work_in":format(s.work_in,".17g"),
                "dissipation":format(s.dissipation,".17g"),
                "energy_balance_residual":format(s.energy_balance_residual,".17g"),
            })
        summaries.append({
            "case_id":case.case_id,"family":case.family,"omega":case.omega,
            "zeta":case.zeta,"amplitude":case.amplitude,"x0":case.x0,
            "x1":case.x1,"steps":case.steps,
            "field_evaluations_integration":run.field_evaluations_integration,
            "field_evaluations_reporting":run.field_evaluations_reporting,
            "final_y":format(ss[-1].y,".17g"),
            "final_dy":format(ss[-1].dy,".17g"),
            "initial_energy":format(ss[0].energy,".17g"),
            "final_energy":format(ss[-1].energy,".17g"),
            "max_exact_error":format(max_err,".17g") if max_err is not None else "",
            "energy_nonincreasing":max_increase<=1e-11,
            "max_positive_energy_increase":format(max_increase,".17g"),
            "max_abs_balance_residual":format(max_balance,".17g"),
            "mesh_difference_final":format(mesh_diff,".17g"),
        })
        print(f"{case.case_id}: y_final={ss[-1].y:.8f} E_final={ss[-1].energy:.8g} "
              f"balance_max={max_balance:.2e} mesh_diff={mesh_diff:.2e}")
    if len(states)!=3006 or len(summaries)!=6:
        raise AssertionError("incorrect EQ-F4 applied bank coverage")
    _write_csv(out/"applied_states_f4.csv",STATE_FIELDS,states)
    _write_csv(out/"applied_summary_f4.csv",SUMMARY_FIELDS,summaries)
    manifest={
        "protocol":"EQ-F4-APPLIED/1.0",
        "integrator":"RK4_CLASSICAL",
        "core":"C23 (via Python ctypes FFI)",
        "ffi_abi":engine.abi_version,
        "features":engine.features,
        "bank_sha256":hashlib.sha256((ROOT/"cases"/"EQ_F4_APPLIED.csv").read_bytes()).hexdigest(),
        "cases":len(summaries),"states":len(states),"steps_per_case":500,
        "registered_reference_forcing":False,
        "quadrature":"trapezoidal observational, no extra field calls",
    }
    (out/"applied_manifest_f4.json").write_text(json.dumps(manifest,indent=2)+"\n",
                                                 encoding="utf-8")
    print(f"EQ-F4 applied C23 export PASS: cases={len(summaries)}, states={len(states)}")


if __name__=="__main__":
    main()
