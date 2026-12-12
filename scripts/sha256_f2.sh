#!/bin/sh
# Run from the vMAR.EQUDIF root after the independent R comparison.
set -eu
mkdir -p evidencia/EQ_F2
FILES="cases/EQ_F1_BANCO.csv include/vmar_equdif/equdif.h src/expression.c src/problem.c src/solver.c tests/emit_eq_f2.c tests/test_equdif.c build/eq_f2_states_c.csv build/eq_f2_cases_c.csv reference/compare_R_C_EQ_F2.R reference/run_in_RStudio_EQ_F2.R"
if command -v shasum >/dev/null 2>&1; then
  # Explicit list: no broad globs or recursive workspace scans.
  shasum -a 256 $FILES > evidencia/EQ_F2/09-sha256.txt
elif command -v sha256sum >/dev/null 2>&1; then
  sha256sum $FILES > evidencia/EQ_F2/09-sha256.txt
else
  echo "SHA-256 utility not found" >&2
  exit 1
fi
wc -l evidencia/EQ_F2/09-sha256.txt
