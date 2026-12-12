# EQ-F3 — Independently compare R oracle states to the C23 FFI consumer.
# Run from vMAR.EQUDIF root after 'make emit' and Python FFI bank emission.

stopifnot(
  file.exists("evidencia/EQ_F3/ffi_states_f3.csv"),
  file.exists("evidencia/EQ_F3/ffi_cases_f3.csv"),
  file.exists("evidencia/EQ_F3/ffi_manifest_f3.json"),
  file.exists("reference/compare_R_C_EQ_F2.R")
)

f1_roots <- c(
  file.path("..", "vMAR.EQUDIF_EQ_F1", "evidencia", "EQ_F1"),
  file.path("evidencia", "EQ_F1")
)
f1_root <- f1_roots[[1L]]
for (candidate in f1_roots) {
  if (file.exists(file.path(candidate, "01-casos-r.csv")) &&
      file.exists(file.path(candidate, "02-estados-r.csv"))) {
    f1_root <- candidate
    break
  }
}
summary_r <- file.path(f1_root, "01-casos-r.csv")
states_r <- file.path(f1_root, "02-estados-r.csv")
if (!file.exists(summary_r)) {
  cat("Selecciona EQ-F1: 01-casos-r.csv\n")
  summary_r <- file.choose()
}
if (!file.exists(states_r)) {
  cat("Selecciona EQ-F1: 02-estados-r.csv\n")
  states_r <- file.choose()
}
summary_r <- normalizePath(summary_r, mustWork=TRUE)
states_r <- normalizePath(states_r, mustWork=TRUE)

source("reference/compare_R_C_EQ_F2.R", encoding="UTF-8")
resultado <- capture.output({
  comparacion <- compare_eq_f2(
    states_r=states_r,
    summary_r=summary_r,
    states_c="evidencia/EQ_F3/ffi_states_f3.csv",
    summary_c="evidencia/EQ_F3/ffi_cases_f3.csv",
    out_file="evidencia/EQ_F3/08-paridad-r-ffi.csv",
    atol=1e-10, rtol=1e-8
  )
})
stopifnot(any(grepl("^EQ-F2 R-C23 parity PASS", resultado)))
resultado <- sub("^EQ-F2 R-C23 parity", "EQ-F3 independent R-C23/FFI oracle", resultado)
cat(resultado, sep="\n")
cat("\nCodigo de salida: 0\n")
writeLines(c(resultado,"Codigo de salida: 0"),
           "evidencia/EQ_F3/06-oraculo-r-ffi.log")
writeLines(capture.output(sessionInfo()),
           "evidencia/EQ_F3/07-sesion-r.txt")
writeLines(c(paste("R summary:",summary_r),
             paste("R states:",states_r),
             "C23 FFI states: evidencia/EQ_F3/ffi_states_f3.csv",
             "C23 FFI cases: evidencia/EQ_F3/ffi_cases_f3.csv"),
           "evidencia/EQ_F3/05-origenes.txt")
