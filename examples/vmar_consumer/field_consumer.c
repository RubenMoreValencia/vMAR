#include <vmar/vmar.h>
#include <vmar_equdif/equdif.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct eq_field_context {
    const vmar_equdif_problem *problem;
    const double *input;
} eq_field_context;

static vmar_status eq_field(double time,const double *state,size_t dimension,
                            double *derivative,void *opaque) {
    eq_field_context *context=opaque;
    if (dimension!=1) return VMAR_ERR_DIMENSION;
    vmar_equdif_status st=vmar_equdif_state_space_field(
        context->problem,time,state,context->input,derivative,(uint32_t)dimension);
    return st==VMAR_EQUDIF_OK?VMAR_OK:VMAR_ERR_FIELD;
}

int main(void) {
    const double a[]={-1},b[]={1},c[]={1},d[]={0},initial[]={0},input[]={1};
    vmar_equdif_problem *problem=NULL;
    if (vmar_equdif_problem_state_space(1,1,1,a,b,c,d,0,initial,1,&problem)!=VMAR_EQUDIF_OK)
        return 1;
    double workspace[5],state[]={0},next[]={-1};
    eq_field_context context={problem,input};
    vmar_status status=vmar_step(VMAR_RK4,0,.1,eq_field,&context,state,1,
                                 workspace,5,next);
    double expected=1-exp(-.1);
    int rc=0;
    if (status!=VMAR_OK || fabs(next[0]-expected)>9e-8) rc=2;
    if (!rc) printf("EQ-H01/H02 field integrated by vMAR PASS: x(0.1)=%.12g\n",next[0]);
    vmar_equdif_problem_free(problem);
    return rc;
}
