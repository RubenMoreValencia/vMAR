#!/bin/sh
# Audit EQ-F4 after the independent RStudio run and its dynamic figure.
set -eu
mkdir -p evidencia/EQ_F4
if [ -f build/libvmar_equdif.dylib ]; then
    LIB=build/libvmar_equdif.dylib
elif [ -f build/libvmar_equdif.so ]; then
    LIB=build/libvmar_equdif.so
else
    echo "Missing native shared library: run make shared" >&2
    exit 1
fi
FILES="CMakeLists.txt Makefile LICENSE CITATION.cff CHANGELOG.md README.md README.es.md cases/EQ_F4_APPLIED.csv tests/test_applied.c examples/c/03_applied_oscillator.c python/pyproject.toml python/src/vmar_equdif/applied.py python/tests/test_applied_f4.py examples/python/04_applied_dynamics.py reference/oracle_applied_EQ_F4.R reference/run_in_RStudio_EQ_F4.R reference/plot_in_RStudio_EQ_F4.R docs/EQ_F4_APLICACIONES.md docs/PUBLICACION_GITHUB.md evidencia/EQ_F4/applied_states_f4.csv evidencia/EQ_F4/applied_summary_f4.csv evidencia/EQ_F4/applied_manifest_f4.json evidencia/EQ_F4/06-oraculo-r-c23-aplicado.log evidencia/EQ_F4/07-sesion-r.txt evidencia/EQ_F4/08-paridad-r-c23.csv evidencia/EQ_F4/10-dinamica-matematica.png"
for file in $FILES "$LIB"; do
    if [ ! -f "$file" ]; then
        echo "Missing mandatory EQ-F4 evidence: $file" >&2
        exit 1
    fi
done
if command -v shasum >/dev/null 2>&1; then
    shasum -a 256 $FILES "$LIB" > evidencia/EQ_F4/09-sha256.txt
elif command -v sha256sum >/dev/null 2>&1; then
    sha256sum $FILES "$LIB" > evidencia/EQ_F4/09-sha256.txt
else
    echo "SHA-256 utility unavailable" >&2
    exit 1
fi
wc -l evidencia/EQ_F4/09-sha256.txt
