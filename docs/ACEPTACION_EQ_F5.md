# Secuencia de aceptación — vMAR.EQUDIF 0.5.0.dev1, EQ-F5

Ejecuta en este orden. EQUDIF debe validar el campo; vMAR debe consumirlo como integrador. No se crea commit, tag ni release con estos comandos.

## 0. Preparar rutas en Terminal de macOS

```sh
export EQ_SOURCE="$HOME/Desktop/vMAR_Proyecto/vMAR.EQUDIF_0.5.0_EQ-F5_candidate"
export EQ_BUILD="$HOME/Desktop/vMAR_Proyecto/Validacion_EQUDIF_EQ-F5_0.5.0"
export EQ_PREFIX="$EQ_BUILD/eq-install"
export VMAR_CORE_SOURCE="$HOME/Desktop/vMAR_Proyecto/vMAR"
export VMAR_CORE_BUILD="$EQ_BUILD/vmar-core"
export VMAR_CORE_PREFIX="$EQ_BUILD/vmar-install"
export MACOSX_DEPLOYMENT_TARGET="15.7"
mkdir -p "$EQ_BUILD/evidence/EQ_F5"
cd "$EQ_SOURCE"
```

Si la candidata se integró directamente en el clon GitHub Desktop, usa esa ruta como `EQ_SOURCE`. `VMAR_CORE_SOURCE` debe apuntar a un checkout de vMAR aceptado localmente que incluya `vmar_step`; no dependas de una copia de vMAR incorporada dentro de EQUDIF.

## 1. Reconciliar el cierre anterior EQ-F4

El ZIP fuente recibido contiene `evidencia/EQ_F4/.gitkeep`, no los recibos R. Antes de aceptar EQ-F5, genera/conserva otra vez los recibos con EQ-F4 y su oráculo independiente:

```sh
mkdir -p evidencia/EQ_F4
cmake -S "$EQ_SOURCE" -B "$EQ_BUILD/eq-f4" \
  -DCMAKE_BUILD_TYPE=Release -DVMAR_EQUDIF_BUILD_SHARED=ON \
  -DCMAKE_OSX_DEPLOYMENT_TARGET="$MACOSX_DEPLOYMENT_TARGET"
cmake --build "$EQ_BUILD/eq-f4" --parallel 4
ctest --test-dir "$EQ_BUILD/eq-f4" --output-on-failure
cmake --install "$EQ_BUILD/eq-f4" --prefix "$EQ_BUILD/eq-f4-install"
make shared
export VMAR_EQUDIF_LIBRARY_PATH="$EQ_SOURCE/build/libvmar_equdif.dylib"
python3 -m venv "$EQ_BUILD/python-venv"
export EQ_PYTHON="$EQ_BUILD/python-venv/bin/python"
"$EQ_PYTHON" -m pip install --upgrade pip setuptools wheel
"$EQ_PYTHON" -m pip install -e ./python
"$EQ_PYTHON" -m unittest discover -s python/tests -v
"$EQ_PYTHON" examples/python/04_applied_dynamics.py --out-dir evidencia/EQ_F4
```

En RStudio, ejecuta en este orden:

```r
setwd("/Users/rubenmorevalencia/Desktop/vMAR_Proyecto/vMAR.EQUDIF_0.5.0_EQ-F5_candidate")
source("reference/run_in_RStudio_EQ_F4.R", encoding="UTF-8")
source("reference/plot_in_RStudio_EQ_F4.R", encoding="UTF-8")
```

Se requiere que `run_in_RStudio_EQ_F4.R` compare los seis casos, todos los estados y observables con el oráculo R independiente; guarda `06-oraculo-r-c23-aplicado.log`, `07-sesion-r.txt`, `08-paridad-r-c23.csv` y la figura `10-dinamica-matematica.png`. Luego vuelve a Terminal:

```sh
cd "$EQ_SOURCE"
sh scripts/sha256_f4.sh
```

Si este control no llega a PASS, detente aquí. No uses una salida de C/Python como sustituto de la comparación R ni interpretes `NA` como error cero.

## 2. C23 Release y pruebas nativas EQ-F5

```sh
cmake -S "$EQ_SOURCE" -B "$EQ_BUILD/release" \
  -DCMAKE_BUILD_TYPE=Release -DVMAR_EQUDIF_BUILD_SHARED=ON \
  -DCMAKE_INSTALL_PREFIX="$EQ_PREFIX" \
  -DCMAKE_OSX_DEPLOYMENT_TARGET="$MACOSX_DEPLOYMENT_TARGET"
cmake --build "$EQ_BUILD/release" --parallel 4
ctest --test-dir "$EQ_BUILD/release" --output-on-failure
cmake --install "$EQ_BUILD/release"
"$EQ_BUILD/release/emit_eq_f5" > evidencia/EQ_F5/native_evaluations.csv
```

La suite contiene los contratos históricos F2–F4 y los contratos EQ-H01/H02 estáticos/compartidos. El emisor debe producir 81 filas más encabezado para el banco MIMO.

## 3. Sanitizadores

```sh
cmake -S "$EQ_SOURCE" -B "$EQ_BUILD/sanitize" \
  -DCMAKE_BUILD_TYPE=Debug -DVMAR_EQUDIF_BUILD_SHARED=ON \
  -DCMAKE_C_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer" \
  -DCMAKE_EXE_LINKER_FLAGS="-fsanitize=address,undefined" \
  -DCMAKE_OSX_DEPLOYMENT_TARGET="$MACOSX_DEPLOYMENT_TARGET"
cmake --build "$EQ_BUILD/sanitize" --parallel 4
ctest --test-dir "$EQ_BUILD/sanitize" --output-on-failure
```

No continúes ante fallos, errores de memoria o valores no finitos.

## 4. Consumidor C instalado de EQUDIF

```sh
cmake -S "$EQ_SOURCE/examples/external_consumer" \
  -B "$EQ_BUILD/eq-consumer" -DCMAKE_PREFIX_PATH="$EQ_PREFIX"
cmake --build "$EQ_BUILD/eq-consumer" --parallel 4
ctest --test-dir "$EQ_BUILD/eq-consumer" --output-on-failure
```

Debe pasar `equdif_installed_state_space_consumer` enlazado contra los headers y biblioteca instalados.

## 5. Integración de campo con vMAR

Construye e instala el checkout aceptado de vMAR en un prefijo de validación separado:

```sh
cmake -S "$VMAR_CORE_SOURCE" -B "$VMAR_CORE_BUILD" \
  -DCMAKE_BUILD_TYPE=Release -DVMAR_BUILD_TESTS=ON \
  -DCMAKE_INSTALL_PREFIX="$VMAR_CORE_PREFIX" \
  -DCMAKE_OSX_DEPLOYMENT_TARGET="$MACOSX_DEPLOYMENT_TARGET"
cmake --build "$VMAR_CORE_BUILD" --parallel 4
ctest --test-dir "$VMAR_CORE_BUILD" --output-on-failure
cmake --install "$VMAR_CORE_BUILD"
cmake -S "$EQ_SOURCE/examples/vmar_consumer" \
  -B "$EQ_BUILD/vmar-consumer" \
  -DCMAKE_PREFIX_PATH="$EQ_PREFIX;$VMAR_CORE_PREFIX"
cmake --build "$EQ_BUILD/vmar-consumer" --parallel 4
ctest --test-dir "$EQ_BUILD/vmar-consumer" --output-on-failure
```

Debe pasar `equdif_field_integrated_by_vmar`. Este control demuestra que EQUDIF provee el campo y vMAR ejecuta `vmar_step`; no convierte al integrador en parte del núcleo de EQUDIF.

## 6. Oráculo R independiente EQ-F5

En RStudio:

```r
setwd("/Users/rubenmorevalencia/Desktop/vMAR_Proyecto/vMAR.EQUDIF_0.5.0_EQ-F5_candidate")
source("reference/run_in_RStudio_EQ_F5.R", encoding="UTF-8")
```

Debe aparecer `EQ-F5 independent base-R matrix oracle PASS` con 81 filas y 729 valores (9 columnas numéricas). El CSV de entrada fue generado por el consumidor C23; R vuelve a calcular de forma independiente `Ax+Bu` y `Cx+Du`.

## 7. Python, versión, integridad

En Terminal:

```sh
export VMAR_EQUDIF_LIBRARY_PATH="$EQ_PREFIX/lib/libvmar_equdif.0.5.0.dylib"
"$EQ_PYTHON" -m pip install -e ./python
cd "$EQ_BUILD"
"$EQ_PYTHON" -m unittest discover -s "$EQ_SOURCE/python/tests" -v
cd "$EQ_SOURCE"
grep -n 'project(vmar_equdif VERSION 0.5.0' CMakeLists.txt
grep -n 'version = "0.5.0.dev1"' python/pyproject.toml
shasum -a 256 -c SHA256SUMS
```

Los tests Python deben incluir dimensiones diferentes, `D` feedthrough, entradas constantes/por intervalos suministradas por el caller, copia de datos, rechazo de datos inválidos y las regresiones EQ-F2–F4. Conserva `ctest`, `R-oracle.log`, `SHA256SUMS` y el SHA-256 del ZIP en `$EQ_BUILD`.

## 8. Paso a GitHub Desktop

Integra los archivos en el clon real de `vMAR.EQUDIF`, conserva `.git`, compara el diff con la rama/versión publicada y revisa procedencia/licencias. Mensaje sugerido: `Add MIMO state-space contracts (EQ-F5)`. El commit, tag y release los crea el mantenedor después de aceptar la evidencia completa.
