# Secuencia de aceptación — vMAR 0.2.0-alpha / VM-H03

Ejecuta cada etapa en orden. La carpeta candidata tiene que estar en el checkout que vas a validar; conserva `.git` y la rama de tu repositorio. La secuencia no crea commits, tags ni releases.

## 1. Rutas en Terminal

Para validar una copia de la candidata extraída en el Escritorio:

```bash
export VMAR_SOURCE="$HOME/Desktop/vMAR_Proyecto/vMAR_0.2.0_VM-H03_candidate"
export VMAR_BUILD_DIR="$HOME/Desktop/vMAR_Proyecto/Validacion_vMAR_VM-H03_0.2.0"
export VMAR_PREFIX="$VMAR_BUILD_DIR/install"
export MACOSX_DEPLOYMENT_TARGET="15.7"
cd "$VMAR_SOURCE"
```

Si el candidato se integró al checkout original, cambia `VMAR_SOURCE` a esa carpeta y valida ese árbol. Registra el commit base antes de copiar archivos y revisa los cambios en GitHub Desktop.

## 2. C23 Release

```bash
cmake -S "$VMAR_SOURCE" -B "$VMAR_BUILD_DIR/release" \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX="$VMAR_PREFIX" \
  -DVMAR_BUILD_TESTS=ON \
  -DCMAKE_OSX_DEPLOYMENT_TARGET="$MACOSX_DEPLOYMENT_TARGET"
cmake --build "$VMAR_BUILD_DIR/release" --parallel 4
ctest --test-dir "$VMAR_BUILD_DIR/release" --output-on-failure
cmake --install "$VMAR_BUILD_DIR/release"
```

Confirma PASS en toda la suite y revisa en particular `vmar_step_observation_contracts` y `vmar_core_contracts`.

## 3. Sanitizadores

```bash
cmake -S "$VMAR_SOURCE" -B "$VMAR_BUILD_DIR/sanitize" \
  -DCMAKE_BUILD_TYPE=Debug -DVMAR_BUILD_TESTS=ON \
  -DCMAKE_C_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer" \
  -DCMAKE_EXE_LINKER_FLAGS="-fsanitize=address,undefined" \
  -DCMAKE_OSX_DEPLOYMENT_TARGET="$MACOSX_DEPLOYMENT_TARGET"
cmake --build "$VMAR_BUILD_DIR/sanitize" --parallel 4
ctest --test-dir "$VMAR_BUILD_DIR/sanitize" --output-on-failure
```

No continúes si falla una prueba o aparece un reporte ASan/UBSan.

## 4. Consumidor C con instalación independiente

```bash
cmake -S "$VMAR_SOURCE/examples/external_consumer" \
  -B "$VMAR_BUILD_DIR/consumer" \
  -DCMAKE_PREFIX_PATH="$VMAR_PREFIX"
cmake --build "$VMAR_BUILD_DIR/consumer" --parallel 4
ctest --test-dir "$VMAR_BUILD_DIR/consumer" --output-on-failure
```

Deben pasar `vmar_external_consumer_smoke` y `vmar_step_observation_installed_consumer`.

## 5. Python nativo

Usa el Python 3.10+ y `pip` que empleas para las otras librerías del proyecto:

```bash
python3 -m venv "$VMAR_BUILD_DIR/python-venv"
export VMAR_PYTHON="$VMAR_BUILD_DIR/python-venv/bin/python"
"$VMAR_PYTHON" -m pip install --upgrade 'setuptools>=77' wheel
CC=clang "$VMAR_PYTHON" -m pip install --no-build-isolation --no-deps "$VMAR_SOURCE"
cd "$VMAR_BUILD_DIR"
"$VMAR_PYTHON" -m unittest discover \
  -s "$VMAR_SOURCE/python" -p 'test_direct_api.py' -v
"$VMAR_PYTHON" -m unittest discover \
  -s "$VMAR_SOURCE/python" -p 'test_interop_extended.py' -v
```

Confirma todos los tests, incluidos los tres de `Differential.propose()` y la regresión de `integrate()`.

## 6. Integridad y versión

```bash
cd "$VMAR_SOURCE"
grep -n 'project(vMAR VERSION 0.2.0' CMakeLists.txt
grep -nE 'VMAR_API_VERSION_MINOR 2|VMAR_API_VERSION_PATCH 0' include/vmar/vmar.h
grep -n 'version = "0.2.0a1"' pyproject.toml
shasum -a 256 -c SHA256SUMS
```

El manifiesto general se distribuye en esta candidata. Si una edición posterior modifica fuentes o documentación, actualiza únicamente los hashes de las entradas realmente cambiadas y vuelve a verificar todos los registros.

## 7. Cierre y paso a GitHub Desktop

Con C23, sanitizadores, consumidor instalado, Python y manifiesto en PASS, conserva las salidas y el hash del ZIP en una carpeta externa `VMAR_BUILD_DIR`. En GitHub Desktop revisa cada cambio contra la rama base. El cierre técnico de la candidata no crea el commit ni el tag: el investigador decide el commit, la aceptación y el eventual `v0.2.0` después de revisar la evidencia.

