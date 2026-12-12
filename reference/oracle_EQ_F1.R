# EQ-F1 independent R oracle for the future C23 port.
# Executes only the published R algorithms from a verified source ZIP.
# Does not call vMAR.EQUDIF C code, Python or another native backend.

EQ_F1_SOURCE_SHA256 <-
  "e4279f6b5d8cd2103b0679130a8ef6a84ed91b88811a9e69bc0d8763583a74ae"

.eq_f1_text <- function(x) {
  if (!length(x) || is.na(x)) "" else as.character(x)
}

.eq_f1_load_source <- function(zip_path) {
  if (!file.exists(zip_path)) stop("Missing EQUDIF R source ZIP.", call. = FALSE)
  sha_bin <- Sys.which("shasum")
  if (!nzchar(sha_bin)) stop("shasum is needed to verify the frozen source ZIP.", call. = FALSE)
  output <- suppressWarnings(system2(
    sha_bin, c("-a", "256", shQuote(normalizePath(zip_path))),
    stdout = TRUE, stderr = TRUE
  ))
  actual <- tolower(strsplit(output[[1L]], "[[:space:]]+")[[1L]][1L])
  if (!identical(actual, EQ_F1_SOURCE_SHA256))
    stop("Source ZIP SHA-256 does not match the EQ-F1 frozen revision.", call. = FALSE)

  tmp <- tempfile("eq_f1_source_")
  dir.create(tmp, recursive = TRUE)
  utils::unzip(zip_path, exdir = tmp)
  pkg <- file.path(tmp, "EQUDIF.DSNeuralRNAS")
  if (!file.exists(file.path(pkg, "DESCRIPTION")))
    stop("Source ZIP does not contain the expected package root.", call. = FALSE)

  files <- sort(list.files(file.path(pkg, "R"), pattern = "\\.R$", full.names = TRUE))
  if (length(files) != 98L) stop("Unexpected number of R source modules.", call. = FALSE)
  env <- new.env(parent = globalenv())
  for (path in files) sys.source(path, envir = env, keep.source = FALSE)
  list(env = env, tmp = tmp, module_count = length(files))
}

.eq_f1_exact <- function(reference, x, derivative) {
  if (identical(reference, "none") || !nzchar(reference))
    return(rep(NA_real_, length(x)))
  k <- as.integer(derivative)
  if (reference == "euler_xy" && k == 0L) return(2 * exp(x * x / 2))
  if (reference == "euler_y2" && k == 0L) return(1 / (1 - x))
  if (reference == "h3_exp") return((-1)^k * exp(-x))
  if (reference %in% c("h4_sin", "sin")) {
    phase <- k %% 4L
    if (phase == 0L) return(sin(x))
    if (phase == 1L) return(cos(x))
    if (phase == 2L) return(-sin(x))
    return(-cos(x))
  }
  if (reference == "h4_xsin") {
    if (k == 0L) return(x * sin(x))
    if (k == 1L) return(sin(x) + x * cos(x))
    if (k == 2L) return(2 * cos(x) - x * sin(x))
    if (k == 3L) return(-3 * sin(x) - x * cos(x))
  }
  if (reference == "exp") return(exp(x))
  if (reference == "reciprocal") {
    if (k == 0L) return(1 / x)
    if (k == 1L) return(-1 / (x * x))
  }
  stop(sprintf("Unsupported analytic formula or derivative: %s / %s", reference, k))
}

.eq_f1_evaluate_case <- function(row, env) {
  f <- function(name) get(name, envir = env, mode = "function", inherits = FALSE)
  route <- .eq_f1_text(row$route)
  n <- as.integer(row$steps)
  stage <- "parse"
  source_contract <- ""
  x <- numeric()
  states <- matrix(numeric(), nrow = 0L, ncol = 0L)
  calls_integration <- NA_integer_
  calls_reporting <- NA_integer_
  actual <- "accepted"
  message <- ""

  tryCatch({
    if (route == "euler") {
      stage <- "ir"
      problem <- f("equdif_crear_problema")(
        .eq_f1_text(row$equation),
        condiciones_iniciales = list(x0 = as.numeric(row$x0), y0 = as.numeric(row$y0)),
        dominio = c(as.numeric(row$x0) - 1, as.numeric(row$x1) + 1)
      )
      source_contract <- problem$protocolo
      stage <- "integrate"
      step <- if (n > 0L) (as.numeric(row$x1) - as.numeric(row$x0)) / n else 0
      result <- f("equdif_integrar_euler")(
        problem, paso = step, hasta = as.numeric(row$x1)
      )
      x <- result$x
      states <- matrix(result$y, ncol = 1L, dimnames = list(NULL, "u1"))
      calls_integration <- nrow(result) - 1L
      calls_reporting <- 0L
    } else if (route == "order_n") {
      conditions <- strsplit(.eq_f1_text(row$ics), ";", fixed = TRUE)[[1L]]
      stage <- "parse"
      f("equdif_parsear_orden_n_f20a")(.eq_f1_text(row$equation))
      stage <- "ir"
      ir <- f("equdif_ir_orden_n_f20a")(
        .eq_f1_text(row$equation), conditions, extremo = as.numeric(row$x1)
      )
      source_contract <- ir$contrato
      stage <- "integrate"
      result <- f("equdif_rk4_orden_n_f20b")(ir, n)
      x <- result$trayectoria$x
      states <- result$estados
      calls_integration <- as.integer(4L * result$pasos)
      calls_reporting <- as.integer(nrow(result$tasas_campo))
    } else if (route == "editable") {
      coeff <- c(.eq_f1_text(row$a), .eq_f1_text(row$b),
                 .eq_f1_text(row$c), .eq_f1_text(row$g))
      stage <- "parse"
      for (expr in coeff) f(".equdif_f20l3_compile")(expr)
      stage <- "ir"
      reg <- .eq_f1_text(row$registered_reference)
      ir <- f("equdif_ir_variables_editable_f20l3")(
        a = coeff[[1L]], b = coeff[[2L]], c = coeff[[3L]], g = coeff[[4L]],
        x0 = as.numeric(row$x0), y0 = as.numeric(row$y0), dy0 = as.numeric(row$dy0),
        extremo = as.numeric(row$x1),
        referencia = if (nzchar(reg)) reg else NULL
      )
      source_contract <- ir$contrato
      stage <- "integrate"
      result <- f("equdif_rk4_editable_f20l3")(ir, n)
      x <- result$trayectoria$x
      states <- result$estados
      calls_integration <- as.integer(result$evaluaciones_campo)
      calls_reporting <- 0L
    } else {
      stop(sprintf("Unknown route: %s", route))
    }
  }, error = function(e) {
    actual <<- "rejected"
    message <<- conditionMessage(e)
  })

  matched <- identical(actual, .eq_f1_text(row$expected_status)) &&
    (actual == "accepted" || identical(stage, .eq_f1_text(row$expected_stage)))
  if (actual == "rejected") {
    data <- NULL
    max_err <- NA_real_
  } else {
    reference <- .eq_f1_text(row$analytic_reference)
    data <- do.call(rbind, lapply(seq_len(ncol(states)), function(j) {
      exact <- .eq_f1_exact(reference, x, j - 1L)
      data.frame(
        case_id = .eq_f1_text(row$case_id), method = .eq_f1_text(row$method),
        source_contract = source_contract,
        step_index = seq_along(x) - 1L, x = as.numeric(x),
        state_name = paste0("u", j), derivative_order = j - 1L,
        value = as.numeric(states[, j]), exact_value = as.numeric(exact),
        absolute_error = abs(as.numeric(states[, j]) - as.numeric(exact)),
        reference_quality = if (reference == "none") "not_registered" else "analytic_external",
        stringsAsFactors = FALSE
      )
    }))
    max_err <- if (all(is.na(data$absolute_error))) NA_real_ else max(data$absolute_error, na.rm = TRUE)
  }

  summary <- data.frame(
    case_id = .eq_f1_text(row$case_id), family = route, method = .eq_f1_text(row$method),
    expected = .eq_f1_text(row$expected_status), observed = actual,
    expected_stage = .eq_f1_text(row$expected_stage), observed_stage = stage,
    matched = matched, steps_requested = n,
    effective_step = if (actual == "accepted" && length(x) > 1L) x[[2L]] - x[[1L]] else NA_real_,
    state_count = if (actual == "accepted") ncol(states) else NA_integer_,
    rows_observed = if (actual == "accepted") nrow(states) else NA_integer_,
    max_initial_condition_error = if (actual == "accepted") {
      expected_init <- if (route == "euler") as.numeric(row$y0) else
        if (route == "editable") c(as.numeric(row$y0), as.numeric(row$dy0)) else
        as.numeric(ir$estado_inicial)
      max(abs(as.numeric(states[1L, ]) - expected_init))
    } else NA_real_,
    field_evaluations_integration = calls_integration,
    field_evaluations_reporting = calls_reporting,
    maximum_exact_error = max_err,
    reference = .eq_f1_text(row$analytic_reference),
    source_contract = source_contract,
    stringsAsFactors = FALSE
  )
  issue <- if (nzchar(message)) data.frame(
    case_id = .eq_f1_text(row$case_id), expected_status = .eq_f1_text(row$expected_status),
    observed_status = actual, stage = stage, message = message,
    stringsAsFactors = FALSE
  ) else NULL
  list(summary = summary, states = data, issue = issue)
}

.eq_f1_plot <- function(states, file) {
  ids <- c("EUL_01", "ORD_H3", "ORD_H4", "EDIT_H7")
  grDevices::png(file, width = 1250, height = 840, res = 130)
  on.exit(grDevices::dev.off(), add = TRUE)
  old <- graphics::par(mfrow = c(2, 2), mar = c(4, 4.5, 3, 1))
  on.exit(graphics::par(old), add = TRUE)
  for (id in ids) {
    sub <- states[states$case_id == id & states$state_name == "u1", ]
    if (!nrow(sub)) {
      graphics::plot.new(); graphics::title(main = paste(id, "sin datos")); next
    }
    graphics::plot(sub$x, sub$value, type = "l", col = "#0E689A", lwd = 2.4,
      xlab = "Coordenada x", ylab = "u1 = y", main = paste(id, unique(sub$method)))
    if (any(is.finite(sub$exact_value)))
      graphics::lines(sub$x, sub$exact_value, col = "#C05C2C", lwd = 2, lty = 2)
    graphics::legend("topright", legend = c("Aproximacion", "Referencia analitica"),
      col = c("#0E689A", "#C05C2C"), lty = c(1, 2), bty = "n", cex = 0.8)
  }
}

eq_f1_run_oracle <- function(source_zip,
                             bank_file = "cases/EQ_F1_BANCO.csv",
                             out_dir = "evidencia/EQ_F1") {
  bank <- utils::read.csv(bank_file, stringsAsFactors = FALSE,
                          na.strings = c("", "NA"), check.names = FALSE)
  if (anyDuplicated(bank$case_id)) stop("Duplicate case IDs.", call. = FALSE)
  if (!all(bank$kind %in% c("positive", "negative")))
    stop("Unknown case kind.", call. = FALSE)
  loaded <- .eq_f1_load_source(source_zip)
  on.exit(unlink(loaded$tmp, recursive = TRUE), add = TRUE)
  runs <- lapply(seq_len(nrow(bank)), function(i) .eq_f1_evaluate_case(bank[i, ], loaded$env))
  summary <- do.call(rbind, lapply(runs, `[[`, "summary"))
  state_list <- Filter(Negate(is.null), lapply(runs, `[[`, "states"))
  issue_list <- Filter(Negate(is.null), lapply(runs, `[[`, "issue"))
  states <- if (length(state_list)) do.call(rbind, state_list) else data.frame()
  issues <- if (length(issue_list)) do.call(rbind, issue_list) else data.frame(
    case_id = character(), expected_status = character(), observed_status = character(),
    stage = character(), message = character())
  dir.create(out_dir, showWarnings = FALSE, recursive = TRUE)
  utils::write.csv(summary, file.path(out_dir, "01-casos-r.csv"), row.names = FALSE, na = "")
  utils::write.csv(states, file.path(out_dir, "02-estados-r.csv"), row.names = FALSE, na = "")
  utils::write.csv(issues, file.path(out_dir, "03-errores-r.csv"), row.names = FALSE, na = "")
  writeLines(capture.output(sessionInfo()), file.path(out_dir, "04-sesion-r.txt"))
  writeLines(c(
    "EQ-F1 independent R oracle",
    paste("source_zip:", normalizePath(source_zip)),
    paste("source_sha256:", EQ_F1_SOURCE_SHA256),
    paste("source_R_modules:", loaded$module_count),
    paste("cases:", nrow(summary)),
    paste("cases_matched:", sum(summary$matched)),
    paste("state_records:", nrow(states)),
    "evaluation_count_source: historical algorithmic structure, not wall-time profiling",
    paste("timestamp:", format(Sys.time(), tz = "UTC", usetz = TRUE))
  ), file.path(out_dir, "05-manifiesto-r.txt"))
  tryCatch(
    .eq_f1_plot(states, file.path(out_dir, "06-dinamica-r.png")),
    error = function(e) message("Plot not generated: ", conditionMessage(e))
  )
  cat(sprintf("EQ-F1 R oracle: cases=%d, accepted=%d, expected_rejections=%d, matched=%d\n",
              nrow(summary), sum(summary$observed == "accepted"),
              sum(summary$observed == "rejected"), sum(summary$matched)))
  if (!all(summary$matched))
    stop("EQ-F1 bank contains unexpected R behavior. Inspect 01-casos-r.csv and 03-errores-r.csv.",
         call. = FALSE)
  cat("EQ-F1 independent R oracle PASS (source-specific contract bank)\n")
  invisible(list(summary = summary, states = states, issues = issues))
}

