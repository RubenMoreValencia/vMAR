# Execute from the vMAR.EQUDIF_EQ_F1 folder in RStudio, for example:
# setwd("/Users/rubenmorevalencia/Desktop/vMAR_Proyecto/vMAR.EQUDIF_EQ_F1")
# source("reference/run_in_RStudio_EQ_F1.R", encoding = "UTF-8")

stopifnot(
  file.exists("cases/EQ_F1_BANCO.csv"),
  file.exists("reference/oracle_EQ_F1.R")
)

source("reference/oracle_EQ_F1.R", encoding = "UTF-8")
cat("Selecciona el ZIP EQUDIF.DSNeuralRNAS_0.2.0.27_F20L33_HF1.zip\n")
zip_eq <- file.choose()
stopifnot(file.exists(zip_eq), identical(tolower(tools::file_ext(zip_eq)), "zip"))

eq_f1_result <- eq_f1_run_oracle(
  source_zip = normalizePath(zip_eq, mustWork = TRUE),
  bank_file = "cases/EQ_F1_BANCO.csv",
  out_dir = "evidencia/EQ_F1"
)

cat("\nDirectorio de evidencia:", normalizePath("evidencia/EQ_F1"), "\n")

