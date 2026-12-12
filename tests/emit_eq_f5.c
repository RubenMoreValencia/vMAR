#include "vmar_equdif/equdif.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>

int main(void) {
    const double a[]={-1,0,0,-2},b[]={1,0,0,1};
    const double c[]={1,0,0,1},d[]={.5,0,0,-.25},initial[]={0,0};
    vmar_equdif_problem *p=NULL;
    vmar_equdif_status st=vmar_equdif_problem_state_space(
        2,2,2,a,b,c,d,0,initial,1,&p);
    if (st!=VMAR_EQUDIF_OK) return (int)st;
    puts("step,time,x1,x2,u1,u2,dx1,dx2,y1,y2");
    for (uint32_t i=0;i<=80;i++) {
        double t=(double)i/80;
        double x[]={sin(t),cos(2*t)};
        double u[]={t<.5?1:0,t<.5?0:1};
        double dx[2],y[2];
        st=vmar_equdif_state_space_field(p,t,x,u,dx,2);
        if (st==VMAR_EQUDIF_OK) st=vmar_equdif_state_space_output(p,t,x,u,y,2);
        if (st!=VMAR_EQUDIF_OK) break;
        printf("%u,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g\n",
               i,t,x[0],x[1],u[0],u[1],dx[0],dx[1],y[0],y[1]);
    }
    vmar_equdif_problem_free(p);
    return st==VMAR_EQUDIF_OK?0:(int)st;
}
