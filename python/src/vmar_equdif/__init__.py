"""Public API of the vMAR.EQUDIF C23 native binding, EQ-F5."""

from ._native import NativeLibrary, LibraryNotFoundError, AbiMismatchError, EqudifError
from ._api import Problem, StateSpaceProblem, FormalProblem, Trajectory, State, EULER_EXPLICIT, RK4_CLASSICAL
from .applied import AppliedCase, AppliedState, AppliedRun, analytic_damped, simulate_case

__all__ = [
    "NativeLibrary", "LibraryNotFoundError", "AbiMismatchError", "EqudifError",
    "Problem", "StateSpaceProblem", "FormalProblem", "Trajectory", "State",
    "EULER_EXPLICIT", "RK4_CLASSICAL",
    "AppliedCase", "AppliedState", "AppliedRun", "analytic_damped", "simulate_case",
]
