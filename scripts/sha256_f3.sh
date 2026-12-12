#!/bin/sh
# Run only after the RStudio independent EQ-F3 parity oracle passes.
set -eu
mkdir -p evidencia/EQ_F3
if [ -f build/libvmar_equdif.dylib ]; then
    LIB=build/libvmar_equdif.dylib
elif [ -f build/libvmar_equdif.so ]; then
    LIB=build/libvmar_equdif.so
else
    echo "First compile the native shared library" >&2
    exit 1
fi
FILES="include/vmar_equdif/ffi.h src/ffi.c tests/test_ffi.c python/pyproject.toml python/src/vmar_equdif/_native.py python/src/vmar_equdif/_api.py python/tests/test_native_binding.py examples/python/03_emit_f3_bank.py reference/run_in_RStudio_EQ_F3.R cases/EQ_F1_BANCO.csv evidencia/EQ_F3/ffi_states_f3.csv evidencia/EQ_F3/ffi_cases_f3.csv evidencia/EQ_F3/ffi_manifest_f3.json evidencia/EQ_F3/06-oraculo-r-ffi.log evidencia/EQ_F3/07-sesion-r.txt evidencia/EQ_F3/08-paridad-r-ffi.csv"
for file in $FILES "$LIB"; do
    if [ ! -f "$file" ]; then
        echo "Missing mandatory evidence: $file" >&2
        exit 1
    fi
done
if command -v shasum >/dev/null 2>&1; then
    shasum -a 256 $FILES "$LIB" > evidencia/EQ_F3/09-sha256.txt
elif command -v sha256sum >/dev/null 2>&1; then
    sha256sum $FILES "$LIB" > evidencia/EQ_F3/09-sha256.txt
else
    echo "SHA-256 utility not found" >&2
    exit 1
fi
wc -l evidencia/EQ_F3/09-sha256.txt
