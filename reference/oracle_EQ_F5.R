args <- commandArgs(trailingOnly = TRUE)
native_path <- Sys.getenv("EQ_F5_NATIVE_FILE", unset="")
if (!nzchar(native_path) && length(args)==1L) native_path <- args[[1]]
if (!nzchar(native_path)) stop("set EQ_F5_NATIVE_FILE or pass the native CSV path")
native <- read.csv(native_path, check.names = FALSE)

# Independent base-R matrix algebra for a 2x2 MIMO model. The sampled input
# changes at t=0.5; the caller supplies the interval value at every sample.
A <- matrix(c(-1, 0, 0, -2), 2, 2, byrow = TRUE)
B <- diag(2)
C <- diag(2)
D <- matrix(c(.5, 0, 0, -.25), 2, 2, byrow = TRUE)
reference <- data.frame(step=0:80,time=NA_real_,x1=NA_real_,x2=NA_real_,
  u1=NA_real_,u2=NA_real_,dx1=NA_real_,dx2=NA_real_,y1=NA_real_,y2=NA_real_)
for (i in 0:80) {
  t <- i/80
  x <- c(sin(t),cos(2*t))
  u <- if (t < .5) c(1,0) else c(0,1)
  dx <- drop(A %*% x + B %*% u)
  y <- drop(C %*% x + D %*% u)
  reference$step[i+1L] <- as.integer(i)
  reference[i+1L,2:10] <- c(t,x,u,dx,y)
}

if (nrow(native)!=nrow(reference) || !identical(names(native),names(reference)))
  stop("native evaluation shape/schema differs from independent R oracle")
if (any(!is.finite(as.matrix(native[-1])))) stop("native output contains nonfinite values")
if (!isTRUE(all(native$step==reference$step))) stop("sample indices differ")
delta <- abs(as.matrix(native[-1])-as.matrix(reference[-1]))
scale <- pmax(abs(as.matrix(native[-1])),abs(as.matrix(reference[-1])))
if (any(delta > 1e-12 + 1e-10*scale)) stop("EQ-F5 R/C field or output mismatch")
cat(sprintf("EQ-F5 independent base-R matrix oracle PASS: rows=%d values=%d max_abs=%.17g\n",
  nrow(reference),length(delta),max(delta)))
