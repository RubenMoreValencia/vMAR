#include <vmar_equdif/equdif.h>
#include <stdio.h>

int main(void) {
    const double a[]={-1},b[]={1},c[]={2},d[]={3},x0[]={0};
    const double x[]={0},u[]={1};
    vmar_equdif_problem *p=NULL;
    if (vmar_equdif_problem_state_space(1,1,1,a,b,c,d,0,x0,1,&p)!=VMAR_EQUDIF_OK)
        return 1;
    double dx[1],y[1];
    int rc=0;
    if (vmar_equdif_state_space_field(p,.5,x,u,dx,1)!=VMAR_EQUDIF_OK || dx[0]!=1) rc=2;
    if (vmar_equdif_state_space_output(p,.5,x,u,y,1)!=VMAR_EQUDIF_OK || y[0]!=3) rc=3;
    if (!rc) puts("installed EQ-H01/H02 C consumer PASS");
    vmar_equdif_problem_free(p);
    return rc;
}
