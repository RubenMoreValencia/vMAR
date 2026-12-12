# Optional base-R visual audit: overlapping R and C23-FFI dynamics.
stopifnot(file.exists("evidencia/EQ_F3/ffi_states_f3.csv"))
if (!exists("states_r", inherits=TRUE) || !file.exists(states_r)) {
  cat("Selecciona el oráculo EQ-F1: 02-estados-r.csv\n")
  states_r <- file.choose()
}
states_r <- normalizePath(states_r,mustWork=TRUE)

plot_eq_f3 <- function() {
  r <- utils::read.csv(states_r,stringsAsFactors=FALSE)
  ffi <- utils::read.csv("evidencia/EQ_F3/ffi_states_f3.csv",stringsAsFactors=FALSE)
  grDevices::png("evidencia/EQ_F3/10-dinamica-r-ffi.png",
                 width=1300,height=900,res=125)
  on.exit(grDevices::dev.off(),add=TRUE)
  graphics::par(mfrow=c(2,2),mar=c(4,4,3,1))
  for (cid in c("EUL_01","ORD_H3","EDIT_H7")) {
    rr <- r[r$case_id==cid & r$state_name=="u1",]
    cc <- ffi[ffi$case_id==cid & ffi$state_name=="u1",]
    rr <- rr[order(rr$step_index),]
    cc <- cc[order(cc$step_index),]
    stopifnot(nrow(rr)>1L,nrow(rr)==nrow(cc),
              identical(rr$step_index,cc$step_index))
    graphics::plot(rr$x,rr$value,type="l",col="#225A93",lwd=2,
                   main=paste(cid,"· Estado original y(x)"),
                   xlab="x",ylab="y(x)")
    graphics::lines(cc$x,cc$value,col="#D46A39",lwd=2,lty=2)
    graphics::legend("topleft",c("Oráculo R","Python → FFI → C23"),
                     col=c("#225A93","#D46A39"),lty=c(1,2),lwd=2,bty="n")
  }
  keys <- c("case_id","method","step_index","state_name")
  merged <- merge(r[c(keys,"value")],ffi[c(keys,"value")],by=keys,
                  suffixes=c("_r","_ffi"))
  differences <- abs(merged$value_r-merged$value_ffi)
  graphics::plot(merged$step_index,pmax(differences,1e-17),
                 pch=16,cex=.4,col="#32857A",log="y",
                 xlab="Paso de integración",ylab="|R - FFI| (escala log)",
                 main="Diferencias numéricas · 2.513 estados")
  invisible(max(differences))
}

error_maximo <- plot_eq_f3()
cat(sprintf("Figura disponible: evidencia/EQ_F3/10-dinamica-r-ffi.png (max diff=%.3e)\n",
            error_maximo))
