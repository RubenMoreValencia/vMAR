# Visualization of six source-validated native applied trajectories (base R).
stopifnot(file.exists("evidencia/EQ_F4/applied_states_f4.csv"))

plot_eq_f4 <- function() {
  s <- utils::read.csv("evidencia/EQ_F4/applied_states_f4.csv",
                       stringsAsFactors=FALSE)
  ids_osc <- c("OSC_Z015","OSC_Z100","OSC_Z150")
  ids_forced <- c("FORCE_A000","FORCE_A050","FORCE_A100")
  colors <- c("#225A93","#BF6E28","#33826B")
  grDevices::png("evidencia/EQ_F4/10-dinamica-matematica.png",
                 width=1320,height=880,res=130)
  on.exit(grDevices::dev.off(),add=TRUE)
  graphics::par(mfrow=c(2,2),mar=c(4,4,3,1))

  graphics::plot(NA,NA,xlim=c(0,10),ylim=range(s$y[s$case_id %in% ids_osc]),
                 xlab="Tiempo t",ylab="Desplazamiento y(t)",
                 main="Oscilador · tres regímenes de amortiguamiento")
  for (i in seq_along(ids_osc)) {
    d <- s[s$case_id==ids_osc[i],]
    graphics::lines(d$x,d$y,col=colors[i],lwd=2)
  }
  graphics::legend("topright",ids_osc,col=colors,lty=1,lwd=2,bty="n")

  graphics::plot(NA,NA,xlim=c(0,10),
                 ylim=range(s$energy[s$case_id %in% ids_osc]),
                 xlab="Tiempo t",ylab="Energía física E(t)",
                 main="Disipación observada · E(t) no creciente")
  for (i in seq_along(ids_osc)) {
    d <- s[s$case_id==ids_osc[i],]
    graphics::lines(d$x,d$energy,col=colors[i],lwd=2)
  }

  graphics::plot(NA,NA,xlim=c(0,10),
                 ylim=range(s$y[s$case_id %in% ids_forced]),
                 xlab="Tiempo t",ylab="Respuesta y(t)",
                 main="Sistema forzado · amplitud de entrada")
  for (i in seq_along(ids_forced)) {
    d <- s[s$case_id==ids_forced[i],]
    graphics::lines(d$x,d$y,col=colors[i],lwd=2)
  }
  graphics::legend("topleft",ids_forced,col=colors,lty=1,lwd=2,bty="n")

  d <- s[s$case_id=="FORCE_A100",]
  graphics::plot(d$x,d$energy-d$energy[1L],type="l",lwd=2,
                 col="#225A93",xlab="Tiempo t",ylab="Balance acumulado",
                 main="Conservación energética con trabajo y disipación")
  graphics::lines(d$x,d$work_in-d$dissipation,col="#BF6E28",lwd=2,lty=2)
  graphics::legend("topleft",c("E(t)-E(0)","Trabajo - disipación"),
                   col=c("#225A93","#BF6E28"),lty=c(1,2),lwd=2,bty="n")
  invisible(TRUE)
}

plot_eq_f4()
cat("Figura disponible: evidencia/EQ_F4/10-dinamica-matematica.png\n")
