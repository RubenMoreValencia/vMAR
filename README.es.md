# vMAR.EQUDIF — EQ-F5: sistemas lineales de estado y entradas MIMO

La candidata **0.5.0.dev1** amplía vMAR.EQUDIF con EQ-H01 y EQ-H02 según la Directiva DEH-vMAR 1.0. Conserva las familias EQ-F1–EQ-F4, `FormalProblem.v1` y la ABI FFI 1.0; añade el constructor nativo C23 para `x'=Ax+Bu(t), y=Cx+Du(t)`, con dimensiones independientes, matrices copiadas y operaciones separadas de campo y salida que reciben la entrada del consumidor. Esta entrada puede ser constante, por intervalos ZOH o suministrada por un proveedor validado. vMAR integra el campo; EQUDIF no duplica el integrador ni impone una dependencia obligatoria de compilación con vMAR.

> **Estado:** Aceptación técnica de EQ-F4 y EQ-F5 aprobada en macOS: oráculos R independientes, CTest Release y con sanitizadores (9/9 cada uno), consumidor C instalado, consumidor de campo vMAR y Python (21/21). Se mantiene como candidata de desarrollo 0.5.0.dev1, no como versión estable. La integración en GitHub aún requiere revisar el diff y la procedencia.

## EQ-F5 — contrato funcional inicial

- `A(nx,nx)`, `B(nx,nu)`, `C(ny,nx)`, `D(ny,nu)` en orden por filas; dimensiones configurables dentro de los máximos publicados en el contrato.
- El consumidor determina la entrada y la entrega en cada evaluación; para entradas ZOH, conserva la muestra de cada segmento durante todas las etapas del paso de integración.
- `vmar_equdif_state_space_field()` evalúa `dx/dt`; `vmar_equdif_state_space_output()` evalúa `y`. No integran ni mutan estados.
- EQUDIF no integra esta nueva familia; `examples/vmar_consumer/` demuestra el consumo del campo mediante `vmar_step`.
- La FFI se mantiene en ABI 1.0; `VMAR_EQUDIF_FFI_STATE_SPACE` anuncia la capacidad aditiva. `FormalProblem.v1` no se altera.

Para iniciar la secuencia desde Terminal en macOS, sigue cada fase en [ACEPTACION_EQ_F5.md](docs/ACEPTACION_EQ_F5.md); comienza comprobando los recibos de EQ-F4. No ejecutes el nuevo gate final mientras esa evidencia previa siga sin reconciliarse.

---

# Legado vMAR.EQUDIF — EQ-F4: integración matemática aplicada y publicación

Implementación nativa e independiente de R para las fases **EQ-F2 (matemática validada), EQ-F3 (ABI y consumidores) y EQ-F4 (aplicaciones y publicación)** del ecosistema vMAR. Parte de los contratos aprobados en EQ-F1 y de la fuente `EQUDIF.DSNeuralRNAS_0.2.0.27_F20L33_HF1.zip`.

> **Estado:** EQ-F2 y EQ-F3 ya fueron validados independientemente en RStudio en macOS: 2.513 estados, 18 casos, ABI FFI 1.0 y enlace Python. EQ-F4 presenta nuevas aplicaciones **sin modificar el núcleo C23 ni la ABI aprobados**. El cierre de F4 requiere la validación RStudio de su nuevo banco aplicado. El núcleo no requiere Lexico, PLN, PySINDy ni un motor R.

## EQ-F4 — Experimentación matemática sobre el núcleo congelado

Se incorpora un banco determinista de **6 escenarios** y **3.006 estados**. Permite observar tres regímenes de un oscilador amortiguado y tres niveles de excitación externa en una ecuación forzada. Cada ejecución registra `y(t)`, `y'(t)`, energía física, trabajo de entrada, disipación y residuo del balance energético. Para los osciladores se compara además con la solución analítica y una malla refinada.

No se define la energía física como pérdida de entrenamiento y **un aumento de energía bajo forzamiento es un comportamiento posible y medible**, no un rechazo experimental. Las figuras y referencias se encuentran en `docs/EQ_F4_APLICACIONES.md`.

### Lion C — secuencia EQ-F4

```sh
mkdir -p evidencia/EQ_F4
set -o pipefail

cmake -S . -B build-vmar-equdif -DCMAKE_BUILD_TYPE=Debug -DVMAR_EQUDIF_BUILD_SHARED=ON \
  2>&1 | tee evidencia/EQ_F4/01-cmake.log
cmake --build build-vmar-equdif \
  2>&1 | tee evidencia/EQ_F4/02-compilacion.log
ctest --test-dir build-vmar-equdif --output-on-failure \
  2>&1 | tee evidencia/EQ_F4/03-ctest.log
make check 2>&1 | tee evidencia/EQ_F4/04-make-check.log
make shared 2>&1 | tee evidencia/EQ_F4/05-shared.log
make emit
make build/example_eq_f4_applied
./build/example_eq_f4_applied
```

Se esperan **7 pruebas CTest**: las cinco de EQ-F2/F3 más las dos de dinámica aplicada (estática/compartida). La biblioteca compartida sigue siendo `build/libvmar_equdif.dylib` en macOS.

### Python — consumo aplicado y evidencia

Si mantienes el entorno `.venv-eq-f3`, puedes continuar utilizándolo:

```sh
source .venv-eq-f3/bin/activate
export VMAR_EQUDIF_LIBRARY_PATH="$PWD/build/libvmar_equdif.dylib"
python -m pip install -e ./python
python -m unittest discover -s python/tests -v \
  2>&1 | tee evidencia/EQ_F4/11-python-unittest.log
python examples/python/04_applied_dynamics.py --out-dir evidencia/EQ_F4 \
  2>&1 | tee evidencia/EQ_F4/12-python-aplicaciones.log
```

El conjunto Python completo contiene ahora **21 pruebas**: 9 del enlace F3, 7 de aplicaciones F4 y 5 de contratos nuevos F5. El ejemplo aplicado debe mostrar `EQ-F4 applied C23 export PASS: cases=6, states=3006`. La observación no requiere NumPy ni matplotlib; el modelo de estado F5 expone el campo y deja su integración a vMAR.

Si `vMAR` ya tiene instalado su módulo Python `Differential`, se puede ejecutar opcionalmente:

```sh
python examples/python/05_optional_vmar_differential.py
```

Ese contraste no altera las dependencias de EQUDIF ni es condición para su instalación.

### RStudio R — oráculo aplicado independiente y dinámica

```r
setwd("/Users/rubenmorevalencia/Desktop/vMAR_Proyecto/vMAR.EQUDIF")
stopifnot(file.exists("evidencia/EQ_F4/applied_states_f4.csv"))
source("reference/run_in_RStudio_EQ_F4.R", encoding="UTF-8")
source("reference/plot_in_RStudio_EQ_F4.R", encoding="UTF-8")
```

El oráculo R implementa RK4 de manera independiente, reconstruye y compara los seis casos, las coordenadas, los 3.006 estados, los observables energéticos y los valores ausentes. La figura `evidencia/EQ_F4/10-dinamica-matematica.png` contiene cuatro paneles dinámicos.

Al concluir:

```sh
sh scripts/sha256_f4.sh
```

### Preparación para GitHub

El repositorio conserva `README.md` (inglés), `README.es.md` (español), licencia MIT, `CITATION.cff`, `CHANGELOG.md`, ejemplos C/Python y los contratos matemáticos auditados. Se recomienda publicar el código fuente y conservar los archivos binarios de evidencia local en vez de incorporarlos necesariamente al repositorio. Ver `docs/PUBLICACION_GITHUB.md`.

---

## Legado EQ-F3 — API e interoperabilidad

## Nuevo en EQ-F3 — API e interoperabilidad

La interfaz pública `include/vmar_equdif/ffi.h` utiliza tipos de tamaño conocido, cadenas prestadas durante la llamada, buffers de salida del consumidor y manejadores opacos con liberación explícita. Funciones principales:

- `vmar_equdif_ffi_abi_version`, `..._features`, `..._pointer_width`: *handshake* ABI antes de utilizar la biblioteca.
- `..._problem_euler`, `..._problem_order_n`, `..._problem_editable`: contratos de construcción.
- `..._problem_from_formal_v1`: acepta un `FormalProblem.v1` de otro proveedor; **valida su matemática** en el núcleo C antes de crear el problema.
- `..._integrate`, `..._trajectory_copy_state`, `..._trajectory_info`: integración y extracción de copias seguras de estados y contadores.
- `..._problem_release`, `..._trajectory_release`: liberación del recurso nativo y anulación del puntero del llamador.

La ABI es `1.0` y el paquete Python `vmar-equdif` tiene versión de desarrollo `0.3.0.dev1`. El núcleo C23 mantiene la misma matemática de EQ-F2; no se cambió la definición de Euler, RK4 ni las tolerancias de su banco.

### Secuencia EQ-F3 en Lion C

Desde la carpeta raíz, con la biblioteca de EQ-F2 ya conocida:

```sh
mkdir -p evidencia/EQ_F3
set -o pipefail

cmake -S . -B build-vmar-equdif -DCMAKE_BUILD_TYPE=Debug -DVMAR_EQUDIF_BUILD_SHARED=ON \
  2>&1 | tee evidencia/EQ_F3/01-cmake.log
cmake --build build-vmar-equdif \
  2>&1 | tee evidencia/EQ_F3/02-compilacion.log
ctest --test-dir build-vmar-equdif --output-on-failure \
  2>&1 | tee evidencia/EQ_F3/03-ctest.log
make check 2>&1 | tee evidencia/EQ_F3/04-make-check.log
make shared 2>&1 | tee evidencia/EQ_F3/05-shared.log
make emit

make build/example_eq_f3_ffi
./build/example_eq_f3_ffi
```

Se esperan **5 pruebas CTest** (las tres de EQ-F2 y dos nuevas de ABI FFI). La biblioteca se instala opcionalmente con:

```sh
cmake --install build-vmar-equdif --prefix "$PWD/build-vmar-equdif/stage"
```

### Secuencia EQ-F3 en Python

Usar Python 3.10 o posterior (macOS/RStudio no se ven afectados):

```sh
python3 -m venv .venv-eq-f3
source .venv-eq-f3/bin/activate
export VMAR_EQUDIF_LIBRARY_PATH="$PWD/build/libvmar_equdif.dylib"

python -m pip install -e ./python
python -m unittest discover -s python/tests -v \
  2>&1 | tee evidencia/EQ_F3/11-python-unittest.log

python examples/python/01_integrate.py
python examples/python/02_formal_problem.py
python examples/python/03_emit_f3_bank.py --out-dir evidencia/EQ_F3 \
  2>&1 | tee evidencia/EQ_F3/12-python-emision.log
```

El *binding* no requiere NumPy, pandas ni un paquete R. El emisor Python usa **exclusivamente la FFI C23** y verifica primero su paridad local contra los CSV C23 de EQ-F2. Debe mostrar `states=2513, cases=18` y emitir `evidencia/EQ_F3/ffi_states_f3.csv` y `ffi_cases_f3.csv`.

### Secuencia EQ-F3 en RStudio R

```r
setwd("/Users/rubenmorevalencia/Desktop/vMAR_Proyecto/vMAR.EQUDIF")
stopifnot(file.exists("evidencia/EQ_F3/ffi_states_f3.csv"))
source("reference/run_in_RStudio_EQ_F3.R", encoding="UTF-8")
source("reference/plot_in_RStudio_EQ_F3.R", encoding="UTF-8")
```

El script compara **R original ↔ estados exportados por Python desde C23**, con los mismos controles de orden, valores, rechazos y costo de campo de EQ-F2. Si no localiza los dos archivos R de EQ-F1 en la carpeta hermana, se seleccionan mediante `file.choose()`. Tras un PASS:

```sh
sh scripts/sha256_f3.sh
```

El registro incluye la biblioteca compartida, los archivos del enlace FFI, pruebas, estados exportados, el resultado del oráculo R y la sesión RStudio.

La extensión semántica queda **preparada, pero no implementada**: proveedores futuros como `vMAR.Lexico` o `vMAR.PLN` deberán entregar una propuesta `FormalProblem.v1` verificable; ninguna expresión se ejecutará como código arbitrario. Consultar `docs/EQ_F3_INTEROPERABILIDAD.md`.

---

## Legado EQ-F2 — Núcleo matemático

## Matemática y límites

| Ruta | Problema | Método | Registro |
| --- | --- | --- | --- |
| `euler` | `y'=f(x,y)` restringida | `EULER_EXPLICIT` | `N` evaluaciones de integración, `0` de reporte |
| `order_n` | EDO lineal de coeficientes constantes, `2 <= n <= 12`, con n condiciones iniciales | `RK4_CLASSICAL` | `4N` integración, `N+1` reporte |
| `editable` | `a(x)y''+b(x)y'+c(x)y=g(x)` | `RK4_CLASSICAL` | `4N` integración, `0` reporte |

RK4 integra **los estados originales**: `u1=y`, `u2=y'`, …, `un=y^(n-1)`. Euler permanece como ruta histórica explícita; **no se reemplaza el valor por defecto 0.05 del paquete R**. El banco EQ-F1 pasa sus pasos de forma explícita.

La gramática editable admite solo números finitos, `x`, operaciones `+ - * /`, exponentes literales `0..3`, `sin`, `cos`, `exp`; hasta 160 caracteres, 40 nodos y profundidad de expresiones 12. No evalúa código arbitrario. Las referencias `exp`, `sin` y `reciprocal` se verifican antes de la integración; ausencia de referencia **no equivale a error cero**.

El banco contiene 18 casos: 9 válidos y 9 rechazos deliberados. Los rechazos tienen códigos estables; no se comparan textos de error de R y C.

## Lion C / Terminal — secuencia habitual

Abrir la carpeta raíz de este repositorio (`vMAR.EQUDIF`) en CLion o Terminal:

```sh
mkdir -p evidencia/EQ_F2
set -o pipefail

cmake -S . -B build-vmar-equdif -DCMAKE_BUILD_TYPE=Debug -DVMAR_EQUDIF_BUILD_SHARED=ON \
  2>&1 | tee evidencia/EQ_F2/01-cmake.log
cmake --build build-vmar-equdif \
  2>&1 | tee evidencia/EQ_F2/02-compilacion.log
ctest --test-dir build-vmar-equdif --output-on-failure \
  2>&1 | tee evidencia/EQ_F2/03-ctest.log
make check 2>&1 | tee evidencia/EQ_F2/04-make-check.log
make shared 2>&1 | tee evidencia/EQ_F2/05-shared.log
make emit
make build/example_eq_f2
./build/example_eq_f2
wc -l build/eq_f2_states_c.csv build/eq_f2_cases_c.csv
```

Resultados esperados: `test_equdif PASS`; `EQ-F2 C23 deterministic emit PASS, cases=18`; archivo de estados con **2.514 líneas** (incluida cabecera), archivo de resumen con **19 líneas**. En macOS la biblioteca compartida es `build/libvmar_equdif.dylib`; en Linux `build/libvmar_equdif.so`.

El código compilado en C no carga archivos o funciones R. Lee **únicamente** los 18 datos de entrada de `cases/EQ_F1_BANCO.csv` y produce:

- `build/eq_f2_states_c.csv`: estados, índice, método y coordenada;
- `build/eq_f2_cases_c.csv`: aceptación, etapa, costo de integración/reporte y código de estado nativo.

## RStudio R — oráculo independiente

Tras ejecutar EQ-F1 con la fuente original R y generar `01-casos-r.csv` y `02-estados-r.csv`:

```r
setwd("/Users/rubenmorevalencia/Desktop/vMAR_Proyecto/vMAR.EQUDIF")
stopifnot(file.exists("build/eq_f2_states_c.csv"),
          file.exists("build/eq_f2_cases_c.csv"))
source("reference/run_in_RStudio_EQ_F2.R", encoding = "UTF-8")
```

El ejecutor localiza automáticamente las evidencias de la carpeta hermana `vMAR.EQUDIF_EQ_F1/evidencia/EQ_F1` o dentro del propio repositorio; si no están ahí, permite seleccionarlas con `file.choose()` sin juntar carpetas C y R. Si necesitas **volver a generar el oráculo R independiente**, ejecuta previamente `source("reference/run_in_RStudio_EQ_F1.R", encoding="UTF-8")`: escogerás el ZIP original de EQUDIF R, sin copiar su código al núcleo C. La comparación exige idénticas claves de estados, estados finitos, estados dentro de `atol=1e-10` y `rtol=1e-8`, misma etapa de rechazo y mismos contadores de evaluaciones; registra `evidencia/EQ_F2/08-paridad-r-c23.csv`. No se reutilizan los resultados de C como referencia R.

Para concluir la evidencia:

```sh
sh scripts/sha256_f2.sh
```

## Uso de la API C23

Ver `examples/c/01_order_n.c`. Las tres fábricas `vmar_equdif_problem_euler`, `vmar_equdif_problem_order_n`, `vmar_equdif_problem_editable` generan problemas inmutables con estado propio. `vmar_equdif_integrate` crea una trayectoria con propiedad de memoria del llamador. Cada recurso se libera con `vmar_equdif_problem_free` y `vmar_equdif_trajectory_free`.

La biblioteca se instala mediante CMake (`cmake --install ... --prefix ...`). La futura fase EQ-F3 deberá declarar un ABI FFI versionado para Python y otras lenguas y un adaptador `FormalProblem.v1` para consumidores semánticos.

**Licencia:** MIT. **Alcance:** experimentación y validación matemática; sin decisiones clínicas automáticas.
