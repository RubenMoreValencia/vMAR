# EQ-F4 independent mathematical reference, in base R only.
# This implementation never calls the native C23 library or reads Python code.

.eq_f4_exact_damped <- function(t, omega, zeta) {
  if (zeta < 1) {
    q <- sqrt(1 - zeta^2)
    return(exp(-zeta * omega * t) *
             (cos(omega*q*t) + zeta/q*sin(omega*q*t)))
  }
  if (zeta == 1) return(exp(-omega*t)*(1+omega*t))
  q <- sqrt(zeta^2-1)
  r1 <- omega*(-zeta+q)
  r2 <- omega*(-zeta-q)
  (-r2*exp(r1*t)+r1*exp(r2*t))/(r1-r2)
}

.eq_f4_one <- function(row) {
  id <- as.character(row$case_id)
  family <- as.character(row$family)
  omega <- as.numeric(row$omega)
  zeta <- as.numeric(row$zeta)
  amplitude <- as.numeric(row$amplitude)
  x0 <- as.numeric(row$x0)
  x1 <- as.numeric(row$x1)
  n <- as.integer(row$steps)
  y0 <- as.numeric(row$y0)
  dy0 <- as.numeric(row$dy0)
  stopifnot(family %in% c("oscillator","forced"), n>=4,
            omega>0, zeta>=0, x1>x0,
            all(is.finite(c(omega,zeta,amplitude,x0,x1,y0,dy0))))
  h <- (x1-x0)/n
  x <- x0 + (x1-x0)*(0:n)/n
  u <- matrix(NA_real_,nrow=n+1L,ncol=2L)
  u[1L,] <- c(y0,dy0)
  field <- function(t,state) {
    c(state[2L], amplitude*sin(t) - 2*zeta*omega*state[2L] -
        omega^2*state[1L])
  }
  for (k in seq_len(n)) {
    t <- x[k]
    s <- u[k,]
    k1 <- field(t,s)
    k2 <- field(t+h/2,s+h*k1/2)
    k3 <- field(t+h/2,s+h*k2/2)
    k4 <- field(x[k+1L],s+h*k3)
    u[k+1L,] <- s+h*(k1+2*k2+2*k3+k4)/6
  }
  stopifnot(all(is.finite(u)))
  y <- u[,1L]
  dy <- u[,2L]
  energy <- (dy^2+omega^2*y^2)/2
  input_rate <- amplitude*sin(x)*dy
  damping_rate <- 2*zeta*omega*dy^2
  work <- rep(0,n+1L)
  dissipation <- rep(0,n+1L)
  for (k in 2:(n+1L)) {
    dx <- x[k]-x[k-1L]
    work[k] <- work[k-1L] + dx*(input_rate[k]+input_rate[k-1L])/2
    dissipation[k] <- dissipation[k-1L] +
      dx*(damping_rate[k]+damping_rate[k-1L])/2
  }
  exact <- if (family=="oscillator")
    .eq_f4_exact_damped(x-x0,omega,zeta) else rep(NA_real_,length(x))
  data.frame(
    case_id=id, family=family, step_index=0:n,
    x=x, y=y, dy=dy, energy=energy,
    exact_y=exact, absolute_exact_error=abs(y-exact),
    work_in=work, dissipation=dissipation,
    energy_balance_residual=energy-energy[1L]-work+dissipation,
    stringsAsFactors=FALSE
  )
}

eq_f4_independent_reference <- function(bank="cases/EQ_F4_APPLIED.csv") {
  if (!file.exists(bank)) stop("Missing fixed applied bank",call.=FALSE)
  cases <- utils::read.csv(bank,stringsAsFactors=FALSE)
  if (nrow(cases)!=6L || anyDuplicated(cases$case_id))
    stop("Expected six unique applied cases",call.=FALSE)
  do.call(rbind,lapply(seq_len(nrow(cases)),function(i) .eq_f4_one(cases[i,])))
}

eq_f4_compare <- function(
    bank="cases/EQ_F4_APPLIED.csv",
    ffi_states="evidencia/EQ_F4/applied_states_f4.csv",
    ffi_summary="evidencia/EQ_F4/applied_summary_f4.csv",
    report_file="evidencia/EQ_F4/08-paridad-r-c23.csv",
    atol=1e-10,rtol=1e-8) {
  if (!file.exists(ffi_states) || !file.exists(ffi_summary))
    stop("Missing EQ-F4 native FFI outputs",call.=FALSE)
  r <- eq_f4_independent_reference(bank)
  f <- utils::read.csv(ffi_states,stringsAsFactors=FALSE)
  summary <- utils::read.csv(ffi_summary,stringsAsFactors=FALSE)
  keys <- c("case_id","family","step_index")
  numeric_fields <- c("x","y","dy","energy","exact_y",
                      "absolute_exact_error","work_in","dissipation",
                      "energy_balance_residual")
  if (!all(c(keys,numeric_fields) %in% names(r)) ||
      !all(c(keys,numeric_fields) %in% names(f)))
    stop("Applied state CSV contract mismatch",call.=FALSE)
  key <- function(data) do.call(paste,c(data[keys],sep="|"))
  if (anyDuplicated(key(r)) || anyDuplicated(key(f)) ||
      !setequal(key(r),key(f)))
    stop("Independent R and FFI have different state keys",call.=FALSE)
  joined <- merge(r,f,by=keys,suffixes=c("_r","_c"),sort=TRUE)
  if (nrow(joined)!=3006L || nrow(summary)!=6L ||
      anyDuplicated(summary$case_id) ||
      !setequal(summary$case_id,unique(joined$case_id)))
    stop("Applied coverage or summary mismatch",call.=FALSE)

  max_abs <- 0
  for (field in numeric_fields) {
    a <- joined[[paste0(field,"_r")]]
    b <- joined[[paste0(field,"_c")]]
    if (!identical(is.na(a),is.na(b)))
      stop(paste("Missing-reference mismatch in",field),call.=FALSE)
    selected <- !is.na(a)
    if (any(!is.finite(a[selected])) || any(!is.finite(b[selected])))
      stop("Nonfinite values in applied bank",call.=FALSE)
    d <- abs(a[selected]-b[selected])
    if (length(d)>0L) {
      max_abs <- max(max_abs,d)
      threshold <- atol + rtol*pmax(abs(a[selected]),abs(b[selected]))
      if (any(d>threshold))
        stop(paste("EQ-F4 applied R-C23 difference exceeded tolerance in",field),
             call.=FALSE)
    }
  }
  if (any(summary$field_evaluations_integration != 4L*summary$steps) ||
      any(summary$field_evaluations_reporting != 0L))
    stop("Applied field evaluation counters differ from RK4 contract",call.=FALSE)
  for (id in summary$case_id) {
    j <- joined[joined$case_id==id,]
    j <- j[order(j$step_index),]
    si <- summary[summary$case_id==id,]
    if (abs(si$final_y-j$y_c[nrow(j)])>atol+rtol*abs(j$y_c[nrow(j)]) ||
        abs(si$final_energy-j$energy_c[nrow(j)])>atol+rtol*abs(j$energy_c[nrow(j)]))
      stop(paste("Inconsistent summary for",id),call.=FALSE)
  }
  if (any(abs(joined$energy_balance_residual_c)>1e-4))
    stop("Energy-balance residual exceeds applied contract",call.=FALSE)
  for (id in c("OSC_Z015","OSC_Z100","OSC_Z150")) {
    observed <- joined[joined$case_id==id,]
    observed <- observed[order(observed$step_index),]
    if (any(diff(observed$energy_c)>1e-11) ||
        any(abs(observed$y_c-observed$exact_y_c)>1e-7))
      stop(paste("Oscillator analytic/dissipation invariant mismatch:",id),
           call.=FALSE)
  }
  half <- summary$final_energy[summary$case_id=="FORCE_A050"]
  full <- summary$final_energy[summary$case_id=="FORCE_A100"]
  if (length(half)!=1L || length(full)!=1L || half<=0 ||
      abs(full/half-4)>1e-7)
    stop("Linearity of forcing energy (factor four) failed",call.=FALSE)
  dir.create(dirname(report_file),recursive=TRUE,showWarnings=FALSE)
  utils::write.csv(joined,report_file,row.names=FALSE)
  cat(sprintf("EQ-F4 independent R-C23/FFI applied oracle PASS: cases=%d, states=%d, max_diff=%.3e, atol=%g, rtol=%g\n",
              nrow(summary),nrow(joined),max_abs,atol,rtol))
  invisible(list(states=joined,summary=summary,max_diff=max_abs))
}
