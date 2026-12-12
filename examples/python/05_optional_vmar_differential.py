"""Optional real ecosystem check against an independently installed vMAR.

Requires a vMAR Python distribution exposing ``from vmar import Differential``.
This bridge does not change vMAR.EQUDIF's runtime dependencies or kernel.
"""

from __future__ import annotations

import math
import sys

from vmar_equdif import AppliedCase, NativeLibrary, simulate_case

try:
    from vmar import Differential
except ImportError:
    print("vMAR.Differential unavailable: optional ecosystem check SKIPPED")
    sys.exit(0)


def independently_integrate(case: AppliedCase):
    def field(t,y):
        return (
            float(y[1]),
            case.amplitude*math.sin(t)-2*case.zeta*case.omega*float(y[1])
            -(case.omega**2)*float(y[0]),
        )
    h=(case.x1-case.x0)/case.steps
    res=Differential(field=field,initial_state=[case.y0,case.dy0]).integrate(
        method="rk4",step=h,steps=case.steps)
    return tuple(float(x) for x in res.state)


engine=NativeLibrary()
cases=[
    AppliedCase("OSC_Z015","oscillator",1,.15,0,0,10,500,1,0),
    AppliedCase("FORCE_A100","forced",1,.2,1,0,10,500,0,0),
]
for case in cases:
    native=simulate_case(engine,case).states[-1]
    independently=independently_integrate(case)
    delta=max(abs(native.y-independently[0]),abs(native.dy-independently[1]))
    print(f"{case.case_id}: vMAR.Differential vs vMAR.EQUDIF |delta|={delta:.3e}")
    if delta>1e-8:
        raise AssertionError("Independent vMAR.Differential numerical comparison failed")
print("EQ-F4 optional vMAR.Differential/Equdif comparative check PASS")
