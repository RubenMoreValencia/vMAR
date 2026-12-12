# Execute only after a vMAR.EQUDIF C23 emitter exists in EQ-F2.
# The R oracle is independent and must have run first.

compare_eq_f2 <- function(
    states_r = "evidencia/EQ_F1/02-estados-r.csv",
    summary_r = "evidencia/EQ_F1/01-casos-r.csv",
    states_c = "build/eq_f2_states_c.csv",
    summary_c = "build/eq_f2_cases_c.csv",
    out_file = "evidencia/EQ_F2/08-paridad-r-c23.csv",
    atol = 1e-10, rtol = 1e-8) {
  paths <- c(states_r, summary_r, states_c, summary_c)
  if (!all(file.exists(paths))) stop("Missing R oracle or C23 emitter CSVs.", call. = FALSE)
  if (!is.finite(atol) || !is.finite(rtol) || atol < 0 || rtol < 0)
    stop("Nonnegative finite tolerances are required.", call. = FALSE)
  r <- utils::read.csv(states_r, stringsAsFactors = FALSE)
  c <- utils::read.csv(states_c, stringsAsFactors = FALSE)
  sr <- utils::read.csv(summary_r, stringsAsFactors = FALSE)
  sc <- utils::read.csv(summary_c, stringsAsFactors = FALSE)
  keys <- c("case_id", "method", "step_index", "state_name")
  required_states <- c(keys, "x", "value")
  required_summary <- c("case_id", "observed", "observed_stage",
                        "field_evaluations_integration", "field_evaluations_reporting")
  if (!all(required_states %in% names(r)) || !all(required_states %in% names(c)) ||
      !all(required_summary %in% names(sr)) || !all(required_summary %in% names(sc)))
    stop("CSV contract mismatch in states or case summaries.", call. = FALSE)
  key_fn <- function(x) do.call(paste, c(x[keys], sep = "|"))
  if (anyDuplicated(key_fn(r)) || anyDuplicated(key_fn(c)) ||
      !setequal(key_fn(r), key_fn(c)))
    stop("R and C must contain the same unique state keys.", call. = FALSE)
  if (anyDuplicated(sr$case_id) || anyDuplicated(sc$case_id) ||
      !setequal(sr$case_id, sc$case_id))
    stop("R and C must contain the same case IDs.", call. = FALSE)

  joined <- merge(r[required_states], c[required_states],
                  by = keys, suffixes = c("_r", "_c"), sort = TRUE)
  if (any(!is.finite(joined$value_r)) || any(!is.finite(joined$value_c)))
    stop("Nonfinite states are invalid for this deterministic bank.", call. = FALSE)
  joined$abs_difference <- abs(joined$value_r - joined$value_c)
  joined$threshold <- atol + rtol * pmax(abs(joined$value_r), abs(joined$value_c))
  joined$pass_value <- joined$abs_difference <= joined$threshold
  joined$pass_x <- abs(joined$x_r - joined$x_c) <=
    (atol + rtol * pmax(abs(joined$x_r), abs(joined$x_c)))
  joined$pass <- joined$pass_value & joined$pass_x

  rc <- merge(sr[required_summary], sc[required_summary], by = "case_id",
              suffixes = c("_r", "_c"), sort = TRUE)
  rc$pass_status <- rc$observed_r == rc$observed_c &
    ifelse(rc$observed_r == "rejected",
           rc$observed_stage_r == rc$observed_stage_c, TRUE)
  rc$pass_field_calls <- rc$field_evaluations_integration_r ==
    rc$field_evaluations_integration_c &
    rc$field_evaluations_reporting_r == rc$field_evaluations_reporting_c
  # Missing counts belong to rejected cases. Do not replace NA with zero.
  rc$pass_field_calls[rc$observed_r == "rejected" & rc$observed_c == "rejected"] <- TRUE

  dir.create(dirname(out_file), showWarnings = FALSE, recursive = TRUE)
  utils::write.csv(joined, out_file, row.names = FALSE)
  if (!all(joined$pass) || !all(rc$pass_status) || !all(rc$pass_field_calls))
    stop("EQ-F2 R-C23 parity FAIL: inspect state differences and case summaries.",
         call. = FALSE)
  cat(sprintf("EQ-F2 R-C23 parity PASS: states=%d, cases=%d, atol=%g, rtol=%g\n",
              nrow(joined), nrow(rc), atol, rtol))
  invisible(list(states = joined, cases = rc))
}

# From RStudio after C23 compilation and emission:
# source("reference/compare_R_C_EQ_F2.R", encoding = "UTF-8")
# compare_eq_f2()

