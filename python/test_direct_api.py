"""Tests for pip-installed `from vmar import Differential`."""

import math
import unittest

from vmar import Differential, VmarError


class PythonAPITest(unittest.TestCase):
    def test_exact_reference_and_r_parity(self):
        model = Differential(lambda t, y: (-y[0],), initial_state=[1.0])
        euler = model.integrate(method="euler", step=0.1, steps=10)
        rk4 = model.integrate(method="rk4", step=0.1, steps=10)
        self.assertEqual(len(rk4.states), 11)
        self.assertAlmostEqual(euler.state[0], 0.3486784401, places=13)
        self.assertAlmostEqual(rk4.state[0], 0.3678797744124984, places=13)
        self.assertLess(abs(rk4.state[0] - math.exp(-1)), abs(euler.state[0] - math.exp(-1)))

    def test_vector_and_field_calls(self):
        calls = []

        def field(t, values):
            calls.append(t)
            return -values[0], -2 * values[1]

        result = Differential(field, [1, 1]).integrate(method="rk4", step=0.1, steps=2)
        self.assertEqual(len(calls), 8)
        self.assertEqual(len(result.state), 2)
        self.assertEqual(result.times, (0.0, 0.1, 0.2))

    def test_invalid_parameters(self):
        with self.assertRaises(ValueError):
            Differential(lambda t, y: y, [float("nan")])
        with self.assertRaises(ValueError):
            Differential(lambda t, y: y, [1]).integrate(step=-0.1)
        with self.assertRaises(ValueError):
            Differential(lambda t, y: y, [1]).integrate(method="adam")
        with self.assertRaises(VmarError):
            Differential(lambda t, y: (), [1]).integrate()

    def test_zero_steps(self):
        result = Differential(lambda t, y: (-y[0],), [2]).integrate(steps=0)
        self.assertEqual(result.state, (2.0,))
        self.assertEqual(result.times, (0.0,))

    def test_step_proposal_observes_without_committing(self):
        calls = []
        model = Differential(lambda t, y: (calls.append(t) or -y[0],), [1.0])
        state = (1.0,)
        proposal = model.propose(state, method="rk4", time=0.2, step=0.1)
        self.assertEqual(state, (1.0,))
        self.assertEqual(proposal.time, 0.2)
        self.assertAlmostEqual(proposal.proposed_time, 0.3)
        self.assertEqual(proposal.field_evaluations, 4)
        self.assertEqual(len(calls), 4)
        self.assertAlmostEqual(proposal.state[0], math.exp(-0.1), places=6)

    def test_step_proposal_callback_failure_reports_calls(self):
        calls = 0

        def fail_on_second(_time, _state):
            nonlocal calls
            calls += 1
            if calls == 2:
                raise RuntimeError("controlled callback failure")
            return (-1.0,)

        with self.assertRaisesRegex(VmarError, "after 2 evaluations"):
            Differential(fail_on_second, [1.0]).propose(
                (1.0,), method="rk4", step=0.1
            )

    def test_euler_proposal_counts_one_field_evaluation(self):
        proposal = Differential(lambda _t, _y: (-1.0,), [1.0]).propose(
            (1.0,), method="euler", step=0.1
        )
        self.assertEqual(proposal.field_evaluations, 1)
        self.assertEqual(proposal.state, (0.9,))


if __name__ == "__main__":
    unittest.main(verbosity=2)
