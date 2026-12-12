#include "vmar_equdif/equdif.h"
#include <stdio.h>

int main(void) {
    vmar_equdif_problem *p=NULL;
    vmar_equdif_trajectory *tr=NULL;
    vmar_equdif_status st=vmar_equdif_problem_order_n(
        "y'''+3*y''+3*y'+y=0", "y(0)=1;y'(0)=-1;y''(0)=1",2,&p);
    if (st==VMAR_EQUDIF_OK) st=vmar_equdif_integrate(p,VMAR_EQUDIF_RK4_CLASSICAL,80,&tr);
    if (st!=VMAR_EQUDIF_OK) {
        fprintf(stderr,"EQUDIF error: %s\n",vmar_equdif_status_message(st));
        vmar_equdif_problem_free(p);
        return 1;
    }
    double x=0,u[3]={0};
    vmar_equdif_trajectory_state(tr,80,&x,u,3);
    printf("method=RK4_CLASSICAL x=%.2f y=%.9f integration=%llu reporting=%llu\n",
        x,u[0],(unsigned long long)vmar_equdif_trajectory_field_calls_integration(tr),
        (unsigned long long)vmar_equdif_trajectory_field_calls_reporting(tr));
    vmar_equdif_trajectory_free(tr);
    vmar_equdif_problem_free(p);
    return 0;
}
