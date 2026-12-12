#!/bin/sh
# Hash EQ-F5's versioned source and independent acceptance output.
set -eu
mkdir -p evidencia/EQ_F5
FILES="CMakeLists.txt Makefile CHANGELOG.md CITATION.cff README.md README.es.md include/vmar_equdif/equdif.h include/vmar_equdif/ffi.h src/internal.h src/problem.c src/solver.c src/state_space.c src/ffi.c tests/test_equdif.c tests/test_state_space.c tests/emit_eq_f5.c examples/c/04_state_space.c examples/external_consumer/CMakeLists.txt examples/external_consumer/state_space_consumer.c examples/vmar_consumer/CMakeLists.txt examples/vmar_consumer/field_consumer.c python/pyproject.toml python/src/vmar_equdif/__init__.py python/src/vmar_equdif/_api.py python/src/vmar_equdif/_native.py python/tests/test_state_space_eq_f5.py reference/oracle_EQ_F5.R reference/run_in_RStudio_EQ_F5.R docs/EQ_F5_CONTRATO.md docs/ESTADO_EQ_F5.md docs/ACEPTACION_EQ_F5.md evidencia/EQ_F5/native_evaluations.csv evidencia/EQ_F5/R-oracle.log"
for file in $FILES; do
    if [ ! -f "$file" ]; then
        echo "Missing EQ-F5 acceptance input: $file" >&2
        exit 1
    fi
done
if command -v shasum >/dev/null 2>&1; then
    shasum -a 256 $FILES > evidencia/EQ_F5/SHA256SUMS
elif command -v sha256sum >/dev/null 2>&1; then
    sha256sum $FILES > evidencia/EQ_F5/SHA256SUMS
else
    echo "SHA-256 utility unavailable" >&2
    exit 1
fi
wc -l evidencia/EQ_F5/SHA256SUMS
