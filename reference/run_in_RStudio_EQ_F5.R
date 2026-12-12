# Independent base-R matrix oracle for the EQ-H01/H02 C23 evaluation bank.
stopifnot(file.exists("evidencia/EQ_F5/native_evaluations.csv"))
dir.create("evidencia/EQ_F5",showWarnings=FALSE,recursive=TRUE)
old_file <- Sys.getenv("EQ_F5_NATIVE_FILE",unset=NA_character_)
Sys.setenv(EQ_F5_NATIVE_FILE="evidencia/EQ_F5/native_evaluations.csv")
log_path <- "evidencia/EQ_F5/R-oracle.log"
con <- file(log_path,open="wt",encoding="UTF-8")
sink(con)
ok <- FALSE
tryCatch({
  source("reference/oracle_EQ_F5.R",encoding="UTF-8")
  cat("R independent C23 matrix oracle: PASS\n")
  cat(capture.output(sessionInfo()),sep="\n")
  ok <- TRUE
},finally={
  sink()
  close(con)
  if (is.na(old_file)) Sys.unsetenv("EQ_F5_NATIVE_FILE")
  else Sys.setenv(EQ_F5_NATIVE_FILE=old_file)
})
if (!ok) stop("EQ-F5 independent R oracle did not complete")
cat("EQ-F5 R oracle evidence:",normalizePath(log_path),"\n")
