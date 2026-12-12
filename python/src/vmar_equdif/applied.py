"""EQ-F4 applied second-order dynamics using the historical EQUDIF C23 solver.

Scientific observables (energy, forcing work, damping loss) are calculated
from native, original-state trajectories. No ML loss is mislabeled as energy.
"""

from __future__ import annotations

from dataclasses import dataclass
from math import cos, exp, isfinite, sin, sqrt

from ._api import Problem, RK4_CLASSICAL
from ._native import NativeLibrary


@dataclass(frozen=True)
class AppliedCase:
    case_id: str
    family: str
    omega: float
    zeta: float
    amplitude: float
    x0: float
    x1: float
    steps: int
    y0: float
    dy0: float

    def validate(self) -> None:
        values = (self.omega, self.zeta, self.amplitude,
                  self.x0, self.x1, self.y0, self.dy0)
        if not all(isfinite(v) for v in values):
            raise ValueError("all applied case parameters must be finite")
        if self.family not in ("oscillator", "forced"):
            raise ValueError("unknown applied case family")
        if not self.case_id or "," in self.case_id:
            raise ValueError("case_id must be nonempty and CSV-safe")
        if self.omega <= 0 or self.zeta < 0 or not self.x1 > self.x0:
            raise ValueError("omega must be positive, zeta nonnegative, x1>x0")
        if not isinstance(self.steps, int) or not 4 <= self.steps <= 100000:
            raise ValueError("editable RK4 requires steps in [4,100000]")
        if self.family == "oscillator" and self.amplitude != 0:
            raise ValueError("unforced oscillator must have amplitude zero")
        if self.family == "oscillator" and (self.x0 != 0 or self.y0 != 1 or self.dy0 != 0):
            raise ValueError("oscillator analytic reference requires x0=0,y0=1,dy0=0")


@dataclass(frozen=True)
class AppliedState:
    step_index: int
    x: float
    y: float
    dy: float
    energy: float
    exact_y: float | None
    work_in: float
    dissipation: float
    energy_balance_residual: float


@dataclass(frozen=True)
class AppliedRun:
    case: AppliedCase
    states: tuple[AppliedState, ...]
    field_evaluations_integration: int
    field_evaluations_reporting: int


def analytic_damped(t: float, omega: float, zeta: float) -> float:
    """Exact displacement for unforced damped oscillator y(0)=1,y'(0)=0."""
    if zeta < 1:
        q = sqrt(1-zeta*zeta)
        return exp(-zeta*omega*t) * (
            cos(omega*q*t) + (zeta/q)*sin(omega*q*t)
        )
    if zeta == 1:
        return exp(-omega*t)*(1+omega*t)
    q = sqrt(zeta*zeta-1)
    r1, r2 = omega*(-zeta+q), omega*(-zeta-q)
    return (-r2*exp(r1*t)+r1*exp(r2*t))/(r1-r2)


def _literal(x: float) -> str:
    if not isfinite(x):
        raise ValueError("nonfinite coefficient")
    return format(x,".17g")


def simulate_case(engine: NativeLibrary, case: AppliedCase,
                  *, refine: int = 1) -> AppliedRun:
    """Integrate with native C23 RK4 and evaluate independent observables.

    Energy balance: E(t)-E(0)=∫ A*sin(t)*y'(t)dt - ∫2ζω*y'(t)^2dt.
    The two quadratures are trapezoidal approximations of native states,
    not additional numerical field evaluations of the C23 integrator.
    """
    case.validate()
    if not isinstance(refine, int) or refine < 1 or case.steps*refine > 100000:
        raise ValueError("invalid refinement multiplier")
    damping = 2*case.zeta*case.omega
    restoring = case.omega*case.omega
    forcing = f"{_literal(case.amplitude)}*sin(x)" if case.amplitude else "0"
    with Problem.editable(engine, a="1", b=_literal(damping), c=_literal(restoring),
                          g=forcing, x0=case.x0, y0=case.y0,
                          dy0=case.dy0, x1=case.x1) as problem:
        with problem.integrate(method=RK4_CLASSICAL,steps=case.steps*refine) as tr:
            dim, steps, calls_i, calls_r = tr.info()
            if dim != 2 or calls_i != 4*steps or calls_r != 0:
                raise AssertionError("unexpected native FFI state/cost contract")
            samples = tr.states()
    energy0 = .5*(case.dy0**2+restoring*case.y0**2)
    work = diss = 0.0
    records=[]
    prev = None
    for k,s in enumerate(samples):
        y,dy=s.values
        energy=.5*(dy*dy+restoring*y*y)
        input_rate=case.amplitude*sin(s.x)*dy
        damping_rate=damping*dy*dy
        if prev is not None:
            x_prev, in_prev, damping_prev = prev
            h=s.x-x_prev
            work += h*(in_prev+input_rate)/2
            diss += h*(damping_prev+damping_rate)/2
        exact=analytic_damped(s.x-case.x0,case.omega,case.zeta) \
            if case.family=="oscillator" else None
        records.append(AppliedState(k,s.x,y,dy,energy,exact,
                                    work,diss,energy-energy0-work+diss))
        prev=(s.x,input_rate,damping_rate)
    return AppliedRun(case,tuple(records),calls_i,calls_r)
