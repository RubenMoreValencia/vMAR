#include "vmar_equdif/equdif.h"
#include "vmar_equdif/ffi.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <math.h>
#include <stdio.h>

static void test_siso_constant_input(void) {
    const double a[]={-1},b[]={1},c[]={2},d[]={3},x0[]={0};
    vmar_equdif_problem *p=NULL;
    assert(vmar_equdif_problem_state_space(1,1,1,a,b,c,d,0,x0,1,&p)==VMAR_EQUDIF_OK);
    double x[]={0},u[]={1},dx[]={-9},y[]={-9};
    assert(vmar_equdif_state_space_field(p,.2,x,u,dx,1)==VMAR_EQUDIF_OK && dx[0]==1);
    assert(vmar_equdif_state_space_output(p,.2,x,u,y,1)==VMAR_EQUDIF_OK && y[0]==3);
    x[0]=2;
    assert(vmar_equdif_state_space_field(p,1,x,u,dx,1)==VMAR_EQUDIF_OK && dx[0]==-1);
    assert(vmar_equdif_state_space_output(p,1,x,u,y,1)==VMAR_EQUDIF_OK && y[0]==7);
    vmar_equdif_problem_free(p);
}

static void test_mimo_and_provider_samples(void) {
    const double a[]={-1,0,0,-2},b[]={1,0,0,1};
    const double c[]={1,0,0,1},d[]={.5,0,0,-.25},x0[]={0,0};
    vmar_equdif_problem *p=NULL;
    assert(vmar_equdif_problem_state_space(2,2,2,a,b,c,d,0,x0,1,&p)==VMAR_EQUDIF_OK);
    double x[]={1,2},u_left[]={1,0},u_right[]={0,1},dx[]={0,0},y[]={0,0};
    assert(vmar_equdif_state_space_field(p,.499,x,u_left,dx,2)==VMAR_EQUDIF_OK);
    assert(dx[0]==0 && dx[1]==-4);
    assert(vmar_equdif_state_space_output(p,.499,x,u_left,y,2)==VMAR_EQUDIF_OK);
    assert(y[0]==1.5 && y[1]==2);
    /* Caller changes interval/provider input; the model itself stays immutable. */
    assert(vmar_equdif_state_space_field(p,.5,x,u_right,dx,2)==VMAR_EQUDIF_OK);
    assert(dx[0]==-1 && dx[1]==-3);
    assert(vmar_equdif_state_space_output(p,.5,x,u_right,y,2)==VMAR_EQUDIF_OK);
    assert(y[0]==1 && y[1]==1.75);
    vmar_equdif_problem_free(p);
}

static void test_input_validation_and_copy(void) {
    double a[]={-1},b[]={1},c[]={1},d[]={0},x0[]={0};
    vmar_equdif_problem *p=NULL;
    assert(vmar_equdif_problem_state_space(1,1,1,a,b,c,d,0,x0,1,&p)==VMAR_EQUDIF_OK);
    a[0]=50;b[0]=50; /* constructor owns independent copies */
    double x[]={0},u[]={1},dx[]={0},y[]={0};
    assert(vmar_equdif_state_space_field(p,.5,x,u,dx,1)==VMAR_EQUDIF_OK && dx[0]==1);
    assert(vmar_equdif_state_space_field(p,1.1,x,u,dx,1)==VMAR_EQUDIF_OUT_OF_DOMAIN);
    u[0]=NAN;
    assert(vmar_equdif_state_space_output(p,.5,x,u,y,1)==VMAR_EQUDIF_NONFINITE_VALUE);
    vmar_equdif_problem_free(p);
    const double bad[]={INFINITY};p=NULL;
    assert(vmar_equdif_problem_state_space(1,1,1,bad,b,c,d,0,x0,1,&p)==VMAR_EQUDIF_NONFINITE_VALUE);
    assert(!p);
    assert(vmar_equdif_problem_state_space(129,1,1,a,b,c,d,0,x0,1,&p)==VMAR_EQUDIF_LIMIT_EXCEEDED);
}

static void test_additive_ffi(void) {
    const double a[]={-1},b[]={1},c[]={2},d[]={3},x0[]={0},u[]={1},x[]={0};
    void *p=NULL;
    assert(vmar_equdif_ffi_abi_version()==(1u<<16));
    assert((vmar_equdif_ffi_features()&VMAR_EQUDIF_FFI_STATE_SPACE)!=0);
    assert(vmar_equdif_ffi_problem_state_space(1,1,1,a,b,c,d,0,x0,1,&p)==0);
    double dx[]={0},y[]={0};
    assert(vmar_equdif_ffi_state_space_field(p,.2,x,u,dx,1)==0 && dx[0]==1);
    assert(vmar_equdif_ffi_state_space_output(p,.2,x,u,y,1)==0 && y[0]==3);
    assert(vmar_equdif_ffi_problem_release(&p)==0 && !p);
}

int main(void) {
    test_siso_constant_input();
    test_mimo_and_provider_samples();
    test_input_validation_and_copy();
    test_additive_ffi();
    puts("test_state_space PASS");
    return 0;
}
