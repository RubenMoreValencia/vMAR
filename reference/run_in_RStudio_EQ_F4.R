# EQ-F4 — Applied dynamics R-C23 independent validation; base R only.
stopifnot(file.exists("cases/EQ_F4_APPLIED.csv"),
          file.exists("evidencia/EQ_F4/applied_states_f4.csv"),
          file.exists("evidencia/EQ_F4/applied_summary_f4.csv"))
dir.create("evidencia/EQ_F4",showWarnings=FALSE,recursive=TRUE)
source("reference/oracle_applied_EQ_F4.R",encoding="UTF-8")

resultado <- capture.output({
  reporte <- eq_f4_compare()
})
cat(resultado,sep="\n")
cat("\nCodigo de salida: 0\n")
writeLines(c(resultado,"Codigo de salida: 0"),
           "evidencia/EQ_F4/06-oraculo-r-c23-aplicado.log")
writeLines(capture.output(sessionInfo()),
           "evidencia/EQ_F4/07-sesion-r.txt")
