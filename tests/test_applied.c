/* EQ-F4 physical-energy invariants; the C23 numerical kernel is unchanged. */
#include "vmar_equdif/ffi.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <math.h>
#include <stdio.h>

static void check_oscillator(double zeta) {
    char damping[64];
    assert(snprintf(damping,sizeof damping,"%.17g",2*zeta)>0);
    void *p=NULL,*tr=NULL;
    assert(vmar_equdif_ffi_problem_editable("1",damping,"1","0",
        0,1,0,10,NULL,&p)==0);
    assert(vmar_equdif_ffi_integrate(p,2,500,&tr)==0);
    uint32_t dim=0;uint64_t steps=0,integ=0,report=0;
    assert(vmar_equdif_ffi_trajectory_info(tr,&dim,&steps,&integ,&report)==0);
    assert(dim==2 && steps==500 && integ==2000 && report==0);
    double previous=.5;
    for (uint64_t k=0;k<=steps;k++) {
        double x=0,u[2]={0};
        assert(vmar_equdif_ffi_trajectory_copy_state(tr,k,&x,u,2)==0);
        double energy=.5*(u[0]*u[0]+u[1]*u[1]);
        assert(isfinite(energy));
        assert(energy<=previous+1e-11);
        previous=energy;
    }
    assert(previous<.5);
    assert(vmar_equdif_ffi_trajectory_release(&tr)==0);
    assert(vmar_equdif_ffi_problem_release(&p)==0);
}

int main(void) {
    check_oscillator(.15);
    check_oscillator(1.0);
    check_oscillator(1.5);
    void *p=NULL,*tr=NULL;
    assert(vmar_equdif_ffi_problem_editable("1","0.4","1","1*sin(x)",
        0,0,0,10,NULL,&p)==0);
    assert(vmar_equdif_ffi_integrate(p,2,500,&tr)==0);
    double x=0,u[2]={0};
    assert(vmar_equdif_ffi_trajectory_copy_state(tr,500,&x,u,2)==0);
    assert(fabs(x-10)<1e-14);
    assert(.5*(u[0]*u[0]+u[1]*u[1])>1.0);
    assert(vmar_equdif_ffi_trajectory_release(&tr)==0);
    assert(vmar_equdif_ffi_problem_release(&p)==0);
    puts("test_applied PASS");
    return 0;
}
