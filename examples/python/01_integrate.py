"""Native Euler and RK4 mathematical examples (no NumPy dependency)."""

from math import exp, sin
from vmar_equdif import NativeLibrary, Problem, EULER_EXPLICIT, RK4_CLASSICAL

engine=NativeLibrary()
with Problem.euler(engine,"y'=xy",x0=0,y0=2,x1=.4) as p:
    with p.integrate(method=EULER_EXPLICIT,steps=8) as tr:
        x, y = tr.state(8).x, tr.state(8).values[0]
        print(f"Euler y({x:.1f})={y:.9f} exact={2*exp(x*x/2):.9f} calls={tr.info()[2]}")

with Problem.order_n(engine,"y^(4)+2*y''+y=0",
    "y(0)=0;y'(0)=1;y''(0)=0;y'''(0)=-1",x1=2) as p:
    with p.integrate(method=RK4_CLASSICAL,steps=80) as tr:
        x, y = tr.state(80).x, tr.state(80).values[0]
        n,k,integ,report=tr.info()
        print(f"RK4 y({x:.1f})={y:.9f} exact={sin(x):.9f} states={n} calls={integ}+{report}")
