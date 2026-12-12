#include "vmar_equdif/equdif.h"
#include <stdio.h>

int main(void) {
    const double a[]={0,1,-1,-.4},b[]={0,1};
    const double c[]={1,0},d[]={0};
    const double initial[]={0,0};
    vmar_equdif_problem *problem=NULL;
    vmar_equdif_status st=vmar_equdif_problem_state_space(
        2,1,1,a,b,c,d,0,initial,3,&problem);
    if (st!=VMAR_EQUDIF_OK) return (int)st;
    puts("time,u,dx1,dx2,y");
    for (int i=0;i<4;i++) {
        double t=(double)i,state[]={.1*i,-.05*i};
        double input[]={i<2?0:1},derivative[2],output[1];
        st=vmar_equdif_state_space_field(problem,t,state,input,derivative,2);
        if (st==VMAR_EQUDIF_OK)
            st=vmar_equdif_state_space_output(problem,t,state,input,output,1);
        if (st!=VMAR_EQUDIF_OK) break;
        printf("%.6f,%.6f,%.12g,%.12g,%.12g\n",
               t,input[0],derivative[0],derivative[1],output[0]);
    }
    vmar_equdif_problem_free(problem);
    return st==VMAR_EQUDIF_OK?0:(int)st;
}
