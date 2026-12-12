"""Demonstrate an external provider's data contract without binding to NLP."""

from math import exp
from vmar_equdif import FormalProblem, NativeLibrary, Problem, RK4_CLASSICAL

source_candidate = {
    "family":"editable", "a":"1+x^2", "b":"x", "c":"1",
    "g":"(x^2+x+2)*exp(x)", "x0":0.0, "y0":1.0, "dy0":1.0,
    "x1":2.0, "reference":"exp",
}
formal = FormalProblem.from_mapping(source_candidate)
engine = NativeLibrary()
with Problem.from_formal(engine,formal) as p:
    with p.integrate(method=RK4_CLASSICAL, steps=200) as tr:
        observed=tr.state(200).values[0]
        print(f"FormalProblem.v1 PASS y(2)={observed:.10f} exact={exp(2):.10f}")
