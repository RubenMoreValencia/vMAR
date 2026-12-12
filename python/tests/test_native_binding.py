"""Native ABI, mathematical, ownership and FormalProblem.v1 contracts."""

import math
import unittest

from vmar_equdif import (
    EULER_EXPLICIT, RK4_CLASSICAL, EqudifError, FormalProblem,
    NativeLibrary, Problem,
)


class NativeBindings(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.engine = NativeLibrary()

    def test_01_abi_and_features(self):
        self.assertEqual(self.engine.abi_version, (1, 0))
        self.assertEqual(self.engine.features & 63, 63)
        self.assertTrue(self.engine.features & 64)
        self.assertIn(self.engine.pointer_width, (32, 64))

    def test_02_euler_ownership_and_state(self):
        with Problem.euler(self.engine, "y'=xy", x0=0, y0=2, x1=.4) as p:
            self.assertEqual(p.info(), (1, 0.0, .4))
            self.assertEqual(p.initial(), (2.0,))
            with p.integrate(method=EULER_EXPLICIT, steps=8) as tr:
                self.assertEqual(tr.info(), (1, 8, 8, 0))
                self.assertEqual(tr.state(0).values, (2.0,))
                self.assertLess(abs(tr.state(8).values[0]-2*math.exp(.08)), .03)
                with self.assertRaises(IndexError):
                    tr.state(9)
            with self.assertRaises(RuntimeError):
                tr.info()
        p.close()  # Idempotent

    def test_03_order_n_rk4_original_states(self):
        with Problem.order_n(self.engine, "y'''+3*y''+3*y'+y=0",
                             "y(0)=1;y'(0)=-1;y''(0)=1", x1=2) as p:
            self.assertEqual(p.info(), (3, 0, 2))
            with p.integrate(method=RK4_CLASSICAL, steps=80) as tr:
                self.assertEqual(tr.info(), (3, 80, 320, 81))
                self.assertEqual(tr.state(0).values, (1.0, -1.0, 1.0))
                self.assertLess(abs(tr.state(80).values[0]-math.exp(-2)), 2e-8)

    def test_04_editable_reference(self):
        with Problem.editable(self.engine,a="1+x^2",b="x",c="1",
            g="(x^2+x+2)*exp(x)",x0=0,y0=1,dy0=1,x1=2,
            reference="exp") as p:
            with p.integrate(method=RK4_CLASSICAL, steps=200) as tr:
                self.assertEqual(tr.info(), (2,200,800,0))
                self.assertLess(abs(tr.state(200).values[0]-math.exp(2)),1e-8)

    def test_05_invalid_inputs_and_no_execution(self):
        with self.assertRaises(EqudifError) as e:
            Problem.editable(self.engine,a="system('echo no')",b="0",c="0",
                g="0",x0=0,y0=0,dy0=0,x1=2)
        self.assertEqual(e.exception.status,2)
        with self.assertRaises(EqudifError) as e:
            Problem.editable(self.engine,a="1",b="2/x",c="0",g="0",
                x0=0,y0=1,dy0=-1,x1=2)
        self.assertEqual(e.exception.status,5)
        with self.assertRaises(EqudifError) as e:
            Problem.editable(self.engine,a="1",b="0",c="1",g="0",
                x0=0,y0=0,dy0=1,x1=2,reference="exp")
        self.assertEqual(e.exception.status,8)

    def test_06_formal_problem_v1(self):
        contract = FormalProblem.from_mapping({
            "family":"editable", "a":"1", "b":"2/x", "c":"0", "g":"0",
            "x0":1, "y0":1, "dy0":-1, "x1":2, "reference":"reciprocal",
        })
        with Problem.from_formal(self.engine,contract) as p:
            with p.integrate(method=RK4_CLASSICAL,steps=200) as tr:
                self.assertLess(abs(tr.state(200).values[0]-.5),1e-8)
        with self.assertRaises(EqudifError) as e:
            Problem.from_formal(self.engine,FormalProblem("euler",.4,
                equation="y'=xy",y0=2,contract_version=2))
        self.assertEqual(e.exception.status,1)

    def test_07_trajectory_survives_problem_release(self):
        p = Problem.euler(self.engine,"y'=y^2",x0=0,y0=1,x1=.2)
        tr = p.integrate(method=EULER_EXPLICIT,steps=4)
        p.close()
        try:
            self.assertEqual(tr.info(),(1,4,4,0))
            self.assertGreater(tr.state(4).values[0],1.0)
        finally:
            tr.close()

    def test_08_wrong_method_and_step_count(self):
        with Problem.euler(self.engine,"y'=xy",x0=0,y0=2,x1=.4) as p:
            with self.assertRaises(EqudifError) as e:
                p.integrate(method=RK4_CLASSICAL,steps=8)
            self.assertEqual(e.exception.status,3)
            with self.assertRaises(ValueError):
                p.integrate(method=EULER_EXPLICIT,steps=0)

    def test_09_serial_independent_runs(self):
        for _ in range(3):
            with Problem.order_n(self.engine,"y''+y=0",
                "y(0)=0;y'(0)=1",x1=2) as p:
                with p.integrate(method=RK4_CLASSICAL,steps=80) as tr:
                    self.assertLess(abs(tr.state(80).values[0]-math.sin(2)),1e-7)


if __name__ == "__main__":
    unittest.main()
