"""EQ-F4 mathematical invariants over genuine native C23 trajectories."""

import csv
import math
import unittest
from pathlib import Path

from vmar_equdif import AppliedCase, NativeLibrary, analytic_damped, simulate_case

ROOT=Path(__file__).resolve().parents[2]


def load_cases():
    with (ROOT/"cases"/"EQ_F4_APPLIED.csv").open(newline="",encoding="utf-8") as f:
        records=list(csv.DictReader(f))
    return [AppliedCase(
        x["case_id"],x["family"],float(x["omega"]),float(x["zeta"]),
        float(x["amplitude"]),float(x["x0"]),float(x["x1"]),
        int(x["steps"]),float(x["y0"]),float(x["dy0"])
    ) for x in records]


class AppliedContracts(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.engine=NativeLibrary()
        cls.cases=load_cases()
        cls.runs={case.case_id:simulate_case(cls.engine,case) for case in cls.cases}

    def test_01_bank_and_field_cost(self):
        self.assertEqual(len(self.cases),6)
        self.assertEqual(len(set(self.runs)),6)
        for run in self.runs.values():
            self.assertEqual(len(run.states),501)
            self.assertEqual(run.field_evaluations_integration,2000)
            self.assertEqual(run.field_evaluations_reporting,0)
            self.assertEqual(run.states[0].y,run.case.y0)
            self.assertEqual(run.states[0].dy,run.case.dy0)

    def test_02_analytic_damping_three_regimes(self):
        for case in self.cases[:3]:
            run=self.runs[case.case_id]
            err=max(abs(s.y-s.exact_y) for s in run.states)
            self.assertLess(err,1e-7)
            self.assertAlmostEqual(analytic_damped(0,case.omega,case.zeta),1.0)

    def test_03_dissipation_nonincreasing(self):
        for case in self.cases[:3]:
            run=self.runs[case.case_id]
            diffs=[b.energy-a.energy for a,b in zip(run.states,run.states[1:])]
            self.assertLessEqual(max(diffs),1e-11)
            self.assertLess(run.states[-1].energy,run.states[0].energy)

    def test_04_forcing_can_inject_energy(self):
        unforced=self.runs["FORCE_A000"]
        half=self.runs["FORCE_A050"]
        full=self.runs["FORCE_A100"]
        self.assertEqual(max(abs(s.y) for s in unforced.states),0.0)
        self.assertGreater(full.states[-1].energy,half.states[-1].energy)
        self.assertAlmostEqual(full.states[-1].energy/half.states[-1].energy,4,places=8)
        for a,b in zip(half.states,full.states):
            self.assertAlmostEqual(b.y,2*a.y,places=10)

    def test_05_energy_balance_observational(self):
        for run in self.runs.values():
            self.assertLess(max(abs(s.energy_balance_residual) for s in run.states),1e-4)
            self.assertTrue(all(math.isfinite(s.energy) for s in run.states))
        self.assertTrue(all(s.exact_y is None for s in self.runs["FORCE_A100"].states))

    def test_06_mesh_refinement_independent_run(self):
        case=self.cases[0]
        regular=self.runs[case.case_id]
        refined=simulate_case(self.engine,case,refine=2)
        self.assertEqual(refined.field_evaluations_integration,4000)
        self.assertLess(abs(regular.states[-1].y-refined.states[-1].y),1e-7)
        self.assertAlmostEqual(refined.states[-1].x,case.x1)

    def test_07_reject_invalid_parameters(self):
        invalid=AppliedCase("bad","oscillator",-1,.2,0,0,10,500,1,0)
        with self.assertRaises(ValueError):
            simulate_case(self.engine,invalid)


if __name__=="__main__":
    unittest.main()
