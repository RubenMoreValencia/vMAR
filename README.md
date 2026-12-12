# vMAR.EQUDIF — EQ-F5: Linear State-Space Systems and MIMO Inputs

Candidate **0.5.0.dev1** implements EQ-H01 and EQ-H02 from DEH-vMAR 1.0. It preserves EQ-F1–EQ-F4, `FormalProblem.v1`, and FFI ABI 1.0 while adding a native C23 `x'=Ax+Bu(t), y=Cx+Du(t)` constructor with independent dimensions, copied matrices, and separate field/output evaluations that take input samples from the consumer. Inputs can be constant, zero-order-held by interval, or provided by a validated provider. vMAR integrates the field; EQUDIF does not duplicate the integrator or impose a mandatory build dependency on vMAR.

> **Status:** EQ-F4 and EQ-F5 technical acceptance passed on macOS: independent R oracles, C23 Release and sanitizer CTest (9/9 each), installed C consumer, vMAR field consumer, and Python (21/21). This remains development candidate 0.5.0.dev1, not a stable release. GitHub integration still requires source diff and provenance review.

## EQ-F5 — initial functional contract

- Row-major `A(nx,nx)`, `B(nx,nu)`, `C(ny,nx)`, `D(ny,nu)` with independent dimensions bounded by the published limits.
- The consumer determines and supplies each input sample; for zero-order-held inputs, it keeps the segment value fixed through every integration stage.
- `vmar_equdif_state_space_field()` evaluates `dx/dt`; `vmar_equdif_state_space_output()` evaluates `y`. Neither integrates nor mutates state.
- EQUDIF does not integrate the new family; `examples/vmar_consumer/` demonstrates consuming the field through `vmar_step`.
- FFI remains ABI 1.0; `VMAR_EQUDIF_FFI_STATE_SPACE` advertises the additive feature. `FormalProblem.v1` is unchanged.

Follow [ACEPTACION_EQ_F5.md](docs/ACEPTACION_EQ_F5.md) for the ordered macOS sequence, beginning by reconciling EQ-F4 receipts. Do not run the new final gate while that prerequisite remains unresolved.

---

# Legacy vMAR.EQUDIF — EQ-F4: Applied Mathematical Dynamics and Publication

Native C23 implementation of the EQ-F2 mathematical contracts, extended in **EQ-F3** with a versioned FFI ABI, Python consumer and `FormalProblem.v1`, and in **EQ-F4** with applied systems, mathematical observables, an independent R oracle and publication materials. Based on the original R distribution `EQUDIF.DSNeuralRNAS_0.2.0.27_F20L33_HF1.zip`.

**Status:** EQ-F2 and EQ-F3 have passed independent R–C23 parity in macOS RStudio (2,513 states, 18 cases). FFI ABI 1.0 remains unchanged. EQ-F4 Python package version: `0.4.0.dev1`; its new applied oracle awaits macOS RStudio validation.

## EQ-F4 — Reproducible applied study

The fixed six-case bank `cases/EQ_F4_APPLIED.csv` studies three damped-oscillator regimes (`ζ=0.15`, `1`, `1.5`) and three sinusoidal forcing amplitudes (`A=0`, `0.5`, `1`). All use original-state RK4, 500 steps over `[0,10]`. The consumer exports **3,006 states**, displacement, velocity, physical energy, forcing work, damping dissipation, numerical energy balance, analytic references where available, mesh refinement, and native field evaluation counts.

Physical energy is not an ML training-loss proxy. External forcing can legitimately increase energy. The new independent base-R RK4 implementation verifies these states and physical quantities without depending on C or Python as its source. The core C23 mathematics and ABI are unchanged.

From the repository root on macOS:

```sh
mkdir -p evidencia/EQ_F4
cmake -S . -B build-vmar-equdif -DCMAKE_BUILD_TYPE=Debug -DVMAR_EQUDIF_BUILD_SHARED=ON
cmake --build build-vmar-equdif
ctest --test-dir build-vmar-equdif --output-on-failure
make check
make shared
make emit
make build/example_eq_f4_applied
./build/example_eq_f4_applied

source .venv-eq-f3/bin/activate
export VMAR_EQUDIF_LIBRARY_PATH="$PWD/build/libvmar_equdif.dylib"
python -m pip install -e ./python
python -m unittest discover -s python/tests -v
python examples/python/04_applied_dynamics.py --out-dir evidencia/EQ_F4
```

If this is a new checkout, create `.venv-eq-f3` with `python3 -m venv .venv-eq-f3` before activating it. The optional `examples/python/05_optional_vmar_differential.py` compares with another installed vMAR integrator, without imposing a dependency on it.

In RStudio:

```r
setwd("/Users/rubenmorevalencia/Desktop/vMAR_Proyecto/vMAR.EQUDIF")
source("reference/run_in_RStudio_EQ_F4.R", encoding="UTF-8")
source("reference/plot_in_RStudio_EQ_F4.R", encoding="UTF-8")
```

After the R PASS and the visualization, execute `sh scripts/sha256_f4.sh`. See `docs/EQ_F4_APLICACIONES.md` for the scientific contracts and `docs/PUBLICACION_GITHUB.md` for the publication checklist. `LICENSE` (MIT), `CITATION.cff`, `CHANGELOG.md` and the Spanish [README.es.md](README.es.md) are included.

---

## Legacy EQ-F3 — Native ABI, Python and formal proposals

## EQ-F3 — Native ABI, Python and formal proposals

`include/vmar_equdif/ffi.h` exports version/feature/pointer-width handshakes; constructors for Euler, constant-coefficient order-n and editable problems; a `FormalProblem.v1` constructor; integration; copy-out of original states and field-call counters; and explicit opaque-handle release. The C core validates every mathematical proposal; semantic providers remain optional, independent future producers.

On macOS, run the normal C and Python tests:

```sh
mkdir -p evidencia/EQ_F3
cmake -S . -B build-vmar-equdif -DCMAKE_BUILD_TYPE=Debug -DVMAR_EQUDIF_BUILD_SHARED=ON
cmake --build build-vmar-equdif
ctest --test-dir build-vmar-equdif --output-on-failure
make check
make shared
make emit
./build/example_eq_f3_ffi

python3 -m venv .venv-eq-f3
source .venv-eq-f3/bin/activate
export VMAR_EQUDIF_LIBRARY_PATH="$PWD/build/libvmar_equdif.dylib"
python -m pip install -e ./python
python -m unittest discover -s python/tests -v
python examples/python/01_integrate.py
python examples/python/02_formal_problem.py
python examples/python/03_emit_f3_bank.py --out-dir evidencia/EQ_F3
```

The Python binding requires only the standard library, `ctypes`, and the compiled C23 shared library. It does **not** embed the kernel, bind to R, or depend on NumPy/pandas. The EQ-F3 emitter independently calls the C23 ABI to reproduce the 18-case bank and cross-checks all 2,513 states against the direct C23 emitter before writing its own CSVs.

In RStudio, with the original R EQ-F1 output available:

```r
setwd("/Users/rubenmorevalencia/Desktop/vMAR_Proyecto/vMAR.EQUDIF")
source("reference/run_in_RStudio_EQ_F3.R", encoding="UTF-8")
source("reference/plot_in_RStudio_EQ_F3.R", encoding="UTF-8")
```

The R runner independently compares the original R oracle output with the Python→FFI→C23 states at the unchanged `atol=1e-10`, `rtol=1e-8`, including reject stages and field-call counts. After PASS, run `sh scripts/sha256_f3.sh`. See [README.es.md](README.es.md) for the complete annotated sequence, and `docs/EQ_F3_INTEROPERABILIDAD.md` for the mathematical/ABI contracts.

---

## EQ-F2 — Mathematical core (preserved)

Three implemented families:

1. Historical scalar first-order Euler, `y'=f(x,y)`, with exactly `N` integration field calls.
2. Constant-coefficient linear ODEs, orders 2–12, transformed into a companion system and integrated with classical RK4 in original state order `u1=y`, `u2=y'`, etc.; `4N` integration and `N+1` separate reporting field calls.
3. Editable second-order linear ODEs, `a(x)y''+b(x)y'+c(x)y=g(x)`, integrated with RK4; `4N` field calls, separate registered-reference verification.

The editable-expression parser is restricted to finite scalars, variable `x`, basic arithmetic, literal powers 0–3, `sin`, `cos`, and `exp`. No arbitrary code execution or R runtime is embedded. A missing analytic reference remains **missing**, not a zero error.

## Build and test

```sh
mkdir -p evidencia/EQ_F2
cmake -S . -B build-vmar-equdif -DCMAKE_BUILD_TYPE=Debug -DVMAR_EQUDIF_BUILD_SHARED=ON
cmake --build build-vmar-equdif
ctest --test-dir build-vmar-equdif --output-on-failure
make check
make shared
make emit
./build/example_eq_f2
```

The emitter consumes only `cases/EQ_F1_BANCO.csv` and produces `build/eq_f2_states_c.csv` (2,513 data rows) and `build/eq_f2_cases_c.csv` (18 data rows), with explicit rejects and separated integration/reporting counters. It is **independent of the R oracle implementation**.

## Independent RStudio verification

First generate the original R EQ-F1 outputs independently. From the root of the C23 project in RStudio:

```r
setwd("/Users/rubenmorevalencia/Desktop/vMAR_Proyecto/vMAR.EQUDIF")
source("reference/run_in_RStudio_EQ_F2.R", encoding="UTF-8")
```

The runner locates its sister-folder EQ-F1 evidence, local EQ-F1 evidence, or lets the user select the two R CSVs. If necessary, `source("reference/run_in_RStudio_EQ_F1.R", encoding="UTF-8")` regenerates the original R oracle output after selecting the original EQUDIF R ZIP. It performs a keyed state comparison at declared `atol=1e-10`, `rtol=1e-8`, checks reject stages and field evaluation counts, and writes an auditable parity report. Finish with `sh scripts/sha256_f2.sh` on the command line.

See [README.es.md](README.es.md) for full macOS CLion/Terminal and RStudio sequences and `examples/c/01_order_n.c` for a C23 API consumer. MIT licensed.
