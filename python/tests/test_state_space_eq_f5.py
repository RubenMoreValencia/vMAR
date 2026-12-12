"""EQ-H01/H02: MIMO dimensions and explicit input/provider evaluation."""

import unittest

from vmar_equdif import EqudifError, NativeLibrary, Problem


class StateSpaceContracts(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.engine=NativeLibrary()

    def test_siso_field_and_output_with_feedthrough(self):
        with Problem.state_space(self.engine,A=[[-1]],B=[[1]],C=[[2]],D=[[3]],
                initial=[0],t0=0,t1=1) as p:
            self.assertEqual(p.info(),(1,0,1))
            self.assertEqual(p.initial(),(0,))
            self.assertEqual(p.field(.2,[0],[1]),(1,))
            self.assertEqual(p.output(.2,[0],[1]),(3,))
            self.assertEqual(p.field(1,[2],[1]),(-1,))
            self.assertEqual(p.output(1,[2],[1]),(7,))

    def test_mimo_interval_values_are_caller_supplied(self):
        with Problem.state_space(self.engine,A=[[-1,0],[0,-2]],
                B=[[1,0],[0,1]],C=[[1,0],[0,1]],D=[[.5,0],[0,-.25]],
                initial=[0,0],t0=0,t1=1) as p:
            state=[1,2]
            self.assertEqual(p.field(.499,state,[1,0]),(0,-4))
            self.assertEqual(p.output(.499,state,[1,0]),(1.5,2))
            self.assertEqual(p.field(.5,state,[0,1]),(-1,-3))
            self.assertEqual(p.output(.5,state,[0,1]),(1,1.75))

    def test_constructor_copies_matrices_and_initial_state(self):
        a=[[-1]];b=[[1]];x0=[0]
        with Problem.state_space(self.engine,A=a,B=b,C=[[1]],D=[[0]],
                initial=x0,t0=0,t1=1) as p:
            a[0][0]=100;b[0][0]=100;x0[0]=100
            self.assertEqual(p.initial(),(0,))
            self.assertEqual(p.field(.5,[0],[1]),(1,))

    def test_invalid_matrix_shapes_and_input_dimension(self):
        args=dict(A=[[-1]],B=[[1]],C=[[1]],D=[[0]],initial=[0],t0=0,t1=1)
        bad=dict(args);bad["D"]=[[0,1]]
        with self.assertRaises(ValueError):
            Problem.state_space(self.engine,**bad)
        with Problem.state_space(self.engine,**args) as p:
            with self.assertRaises(ValueError):
                p.field(.5,[0],[1,2])

    def test_nonfinite_and_out_of_domain_rejected(self):
        with Problem.state_space(self.engine,A=[[-1]],B=[[1]],C=[[1]],D=[[0]],
                initial=[0],t0=0,t1=1) as p:
            with self.assertRaises(EqudifError):
                p.output(2,[0],[1])
            with self.assertRaises(EqudifError):
                p.field(.2,[float("nan")],[1])
            with self.assertRaises(EqudifError):
                p.field(.2,[0],[float("inf")])


if __name__=="__main__":
    unittest.main()
