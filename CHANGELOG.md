# Changelog — vMAR C23

## 0.2.0-alpha — VM-H03 proposal-observation candidate

- Added `vmar_step_observe`, an additive C23 API that returns the actual number
  of vector-field evaluations and whether the numerical candidate is valid.
- Preserves `vmar_step`, Euler/RK4, existing neural policies, and the generic
  caller-owned vector-field contract.
- A proposal is not an accepted controller decision and does not commit state
  or time. The caller composes physical, controller, and observer state in its
  vector, then decides whether to confirm the candidate.
- VM-H01 / VM-H02 reuse the existing callback and variable-dimension state;
  no new integrator or state-composition API was added.
- Acceptance evidence and publication remain pending; see
  `docs/VMAR_DEH_VM_H03.md` and `docs/ACEPTACION_VM_H03.md`.

## Unreleased — G0.9-P.3 Python interoperability distribution candidate

- Exposed approved native C23 families to Python: activations, memory,
  scalar-output networks, Euler/RK4 learning fields, control, M0–M3,
  state layout and confirmed tracing.
- Added independent Python tests and an end-to-end consumer example.
- Added bilingual installation guides and explicit coverage/limits.
- Researcher-reported macOS and Google Colab wheel installation succeeded;
  the Colab Python test subprocess exited successfully (`returncode=0`).
- Kept experimental custom activation, regime, adaptive-control and C01
  interfaces outside the expanded Python promise.


## Unreleased — G0.9-P.2 direct Python API

- Introduced installable Python package `vmar-dynamics` (`import vmar`).
- `Differential` delegates Euler/RK4 to compiled C23 source with a typed
  state/trajectory API; no duplicated integrator in Python.
- Validated an independently installed Linux wheel and four contracts.
- Kept experimental scope separate from memory, control and neural bindings.

Changes are documented for a research-stage implementation. This record
does not retrospectively certify an official release.

## Unreleased — G0.9-A.1 distribution preparation

- Install a relocatable CMake package configuration and version file.
- Export `vmar::core` as the supported installed target.
- Provide an independently built and executed C23 consumer smoke test.
- Add bilingual entry documentation, citation metadata and a release audit.
- Keep learning equations, state layout and experimental module boundaries
  unchanged.
- Prepared a **conditional, non-operative** MIT license proposal and a
  source-provenance review register; no public license activated yet.
- G0.9-A.2: researcher-reported AppleClang 17 installation and independent
  consumer test passed; strict historical 14/14 fixture gate and 39/39
  available CTest cases passed (no C01 R Hessian parity in that run).
- G0.9-A.3: added public API/reference, reproduction procedure, contribution
  guidance, release-readiness register, and ownership declaration form.
- After the researcher's explicit ratification of provenance and publication
  identity (2026-11-22), activated the MIT `LICENSE` in the repository root;
  the official GitHub release and repository URL remain pending.

## 0.1.16-alpha — consolidated research baseline

- M0/M1 baseline and experimental M2/M3 multilayer mechanisms.
- Euler/RK4 differential integration, explicit learning memory and control.
- R–C23 contract, trace and numerical parity infrastructure.
- C01 curvature observer remains separately built and non-installed.

The numeric project version is `0.1.16`; `alpha` is the documented
prerelease classification. No stable ABI or 1.0.0 release has been declared.
