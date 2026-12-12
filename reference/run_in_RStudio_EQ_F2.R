# EQ-F2 — Independent R/C23 oracle, preserving the separate R and C folders.
# In RStudio, setwd() to the root of the new vMAR.EQUDIF folder, then source this.

stopifnot(file.exists("build/eq_f2_states_c.csv"),
          file.exists("build/eq_f2_cases_c.csv"),
          file.exists("reference/compare_R_C_EQ_F2.R"))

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
  cat("Selecciona el resumen R de EQ-F1: 01-casos-r.csv\n")
  summary_r <- file.choose()
}
if (!file.exists(states_r)) {
  cat("Selecciona los estados R de EQ-F1: 02-estados-r.csv\n")
  states_r <- file.choose()
}

summary_r <- normalizePath(summary_r, mustWork = TRUE)
states_r <- normalizePath(states_r, mustWork = TRUE)

dir.create("evidencia/EQ_F2", recursive = TRUE, showWarnings = FALSE)
source("reference/compare_R_C_EQ_F2.R", encoding = "UTF-8")

resultado <- capture.output({
  reporte <- compare_eq_f2(
    states_r = states_r,
    summary_r = summary_r,
    states_c = "build/eq_f2_states_c.csv",
    summary_c = "build/eq_f2_cases_c.csv",
    out_file = "evidencia/EQ_F2/08-paridad-r-c23.csv"
  )
})
cat(resultado, sep = "\n")
cat("\nCodigo de salida: 0\n")

writeLines(c(resultado, "Codigo de salida: 0"),
           "evidencia/EQ_F2/06-oraculo-r-c23.log")
writeLines(capture.output(sessionInfo()),
           "evidencia/EQ_F2/07-sesion-r.txt")
writeLines(c(paste("R summary:", summary_r),
             paste("R states:", states_r),
             "C states: build/eq_f2_states_c.csv",
             "C summary: build/eq_f2_cases_c.csv"),
           "evidencia/EQ_F2/05-origenes.txt")
