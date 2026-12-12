"""Emit all EQ-F1 states through the installed C23 FFI, then cross-check C.

The R source is never imported. The RStudio EQ-F3 runner independently
compares these files to the original R oracle's frozen EQ-F1 results.
"""

from __future__ import annotations

import argparse
import csv
import hashlib
import json
from pathlib import Path

from vmar_equdif import (
    EULER_EXPLICIT, RK4_CLASSICAL, EqudifError, NativeLibrary, Problem,
)

ROOT = Path(__file__).resolve().parents[2]
FIELDS_STATES = ["case_id", "method", "step_index", "state_name", "x", "value"]
FIELDS_CASES = ["case_id", "observed", "observed_stage",
                "field_evaluations_integration", "field_evaluations_reporting", "native_status"]


def _num(value: str) -> float:
    return float(value)


def _create(engine: NativeLibrary, row: dict[str, str]) -> Problem:
    route = row["route"]
    if route == "euler":
        return Problem.euler(engine,row["equation"],x0=_num(row["x0"]),
                             y0=_num(row["y0"]),x1=_num(row["x1"]))
    if route == "order_n":
        return Problem.order_n(engine,row["equation"],row["ics"],
                               x1=_num(row["x1"]))
    if route == "editable":
        return Problem.editable(engine,a=row["a"],b=row["b"],c=row["c"],g=row["g"],
            x0=_num(row["x0"]),y0=_num(row["y0"]),dy0=_num(row["dy0"]),
            x1=_num(row["x1"]),reference=row["registered_reference"] or None)
    raise ValueError(f"unknown route {route}")


def _emit_one(engine: NativeLibrary, row: dict[str,str]) -> tuple[list[dict],dict]:
    cid, route = row["case_id"],row["route"]
    stage="ir"
    output=[]
    n_i=n_r=None
    native_status="ok"
    observed="accepted"
    method=EULER_EXPLICIT if route=="euler" else RK4_CLASSICAL
    try:
        with _create(engine,row) as problem:
            stage="integrate"
            with problem.integrate(method=method,steps=int(row["steps"])) as tr:
                dim, steps, n_i, n_r = tr.info()
                for j in range(dim):
                    for k in range(steps+1):
                        sample=tr.state(k)
                        output.append({
                            "case_id":cid, "method":row["method"],
                            "step_index":k,"state_name":f"u{j+1}",
                            "x":format(sample.x,".17g"),
                            "value":format(sample.values[j],".17g"),
                        })
    except (EqudifError, ValueError) as exc:
        observed="rejected"
        status=exc.status if isinstance(exc,EqudifError) else 1
        native_status=exc.detail if isinstance(exc,EqudifError) else "invalid_input"
        if stage=="ir" and route in ("order_n","editable") and status in (2,3,7):
            stage="parse"
    if observed!=row["expected_status"] or stage!=row["expected_stage"]:
        raise AssertionError(f"{cid}: observed {observed}/{stage}, expected "
                             f"{row['expected_status']}/{row['expected_stage']}")
    return output, {
        "case_id":cid, "observed":observed, "observed_stage":stage,
        "field_evaluations_integration":n_i if n_i is not None else "",
        "field_evaluations_reporting":n_r if n_r is not None else "",
        "native_status":native_status,
    }


def _read_csv(path: Path) -> list[dict]:
    with path.open(newline="",encoding="utf-8") as handle:
        return list(csv.DictReader(handle))


def _crosscheck_c(states: list[dict], cases: list[dict]) -> None:
    cs=ROOT/"build"/"eq_f2_states_c.csv"
    cc=ROOT/"build"/"eq_f2_cases_c.csv"
    if not cs.is_file() or not cc.is_file():
        raise FileNotFoundError("Run 'make emit' before EQ-F3 FFI bank emission")
    cstates=_read_csv(cs)
    key=lambda row:(row["case_id"],row["method"],int(row["step_index"]),row["state_name"])
    own={key(r):r for r in states}
    native={key(r):r for r in cstates}
    if len(own)!=len(states) or len(native)!=len(cstates) or own.keys()!=native.keys():
        raise AssertionError("Python FFI/C23 state keys differ")
    for k,a in own.items():
        b=native[k]
        for field in ("x","value"):
            av,bv=float(a[field]),float(b[field])
            if abs(av-bv)>1e-10+1e-8*max(abs(av),abs(bv)):
                raise AssertionError(f"FFI/C23 mismatch at {k}: {field} {av} vs {bv}")
    ccase={r["case_id"]:r for r in _read_csv(cc)}
    if len(ccase)!=len(cases):
        raise AssertionError("FFI/C23 case counts differ")
    for row in cases:
        other=ccase[row["case_id"]]
        for field in ("observed","observed_stage","field_evaluations_integration",
                      "field_evaluations_reporting"):
            if str(row[field])!=other[field]:
                raise AssertionError(f"FFI/C23 case mismatch: {row['case_id']}/{field}")
    print(f"EQ-F3 Python FFI/C23 local parity PASS: states={len(states)}, cases={len(cases)}")


def main() -> None:
    parser=argparse.ArgumentParser()
    parser.add_argument("--out-dir",default="evidencia/EQ_F3")
    args=parser.parse_args()
    out=Path(args.out_dir)
    out.mkdir(parents=True,exist_ok=True)
    engine=NativeLibrary()
    bank=ROOT/"cases"/"EQ_F1_BANCO.csv"
    all_states=[]
    all_cases=[]
    for row in _read_csv(bank):
        states,case=_emit_one(engine,row)
        all_states.extend(states)
        all_cases.append(case)
    if len(all_states)!=2513 or len(all_cases)!=18:
        raise AssertionError("unexpected EQ-F1 bank coverage")
    _crosscheck_c(all_states,all_cases)
    for filename,fields,rows in (
        ("ffi_states_f3.csv",FIELDS_STATES,all_states),
        ("ffi_cases_f3.csv",FIELDS_CASES,all_cases),
    ):
        with (out/filename).open("w",newline="",encoding="utf-8") as handle:
            writer=csv.DictWriter(handle,fieldnames=fields)
            writer.writeheader()
            writer.writerows(rows)
    manifest={
        "protocol":"EQ-F3-FFI-PARITY/1.0",
        "contract":"FormalProblem.v1",
        "ffi_abi":engine.abi_version,
        "kernel_api":engine.kernel_api_version,
        "features":engine.features,
        "bank_sha256":hashlib.sha256(bank.read_bytes()).hexdigest(),
        "cases":len(all_cases),
        "states":len(all_states),
        "accepted":sum(c["observed"]=="accepted" for c in all_cases),
        "rejected":sum(c["observed"]=="rejected" for c in all_cases),
    }
    (out/"ffi_manifest_f3.json").write_text(json.dumps(manifest,indent=2)+"\n",encoding="utf-8")
    print(f"EQ-F3 FFI bank emitted: cases={len(all_cases)} states={len(all_states)} "
          f"accepted={manifest['accepted']} rejected={manifest['rejected']}")


if __name__=="__main__":
    main()
