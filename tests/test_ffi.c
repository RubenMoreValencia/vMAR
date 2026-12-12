#include "vmar_equdif/ffi.h"
#include "vmar_equdif/equdif.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>

int main(void) {
    assert(vmar_equdif_ffi_abi_version()==(1u<<16));
    assert(vmar_equdif_ffi_kernel_api_version()==vmar_equdif_api_version());
    assert((vmar_equdif_ffi_features()&127u)==127u);
    assert(vmar_equdif_ffi_pointer_width()==sizeof(void*)*8u);
    assert(vmar_equdif_ffi_problem_release(NULL)==VMAR_EQUDIF_INVALID_INPUT);
    void *p=NULL,*tr=NULL;
    assert(vmar_equdif_ffi_problem_order_n("y'''+3*y''+3*y'+y=0",
        "y(0)=1;y'(0)=-1;y''(0)=1",2.0,&p)==VMAR_EQUDIF_OK);
    assert(p!=NULL);
    double x0=0,x1=0,y[12]={0};uint32_t n=0;
    assert(vmar_equdif_ffi_problem_info(p,&n,&x0,&x1)==VMAR_EQUDIF_OK);
    assert(n==3 && x0==0 && x1==2);
    assert(vmar_equdif_ffi_problem_copy_initial(p,y,2)==VMAR_EQUDIF_INVALID_INPUT);
    assert(vmar_equdif_ffi_problem_copy_initial(p,y,3)==VMAR_EQUDIF_OK);
    assert(y[0]==1 && y[1]==-1 && y[2]==1);
    assert(vmar_equdif_ffi_integrate(p,1,80,&tr)==VMAR_EQUDIF_UNSUPPORTED_FAMILY);
    assert(!tr);
    assert(vmar_equdif_ffi_integrate(p,2,80,&tr)==VMAR_EQUDIF_OK);
    assert(tr);
    uint64_t steps=0,calls=0,report=0;
    assert(vmar_equdif_ffi_trajectory_info(tr,&n,&steps,&calls,&report)==VMAR_EQUDIF_OK);
    assert(n==3 && steps==80 && calls==320 && report==81);
    double t=0;
    assert(vmar_equdif_ffi_trajectory_copy_state(tr,80,&t,y,2)==VMAR_EQUDIF_INVALID_INPUT);
    assert(vmar_equdif_ffi_trajectory_copy_state(tr,80,&t,y,3)==VMAR_EQUDIF_OK);
    assert(fabs(t-2)<1e-14 && fabs(y[0]-exp(-2))<2e-8);
    assert(vmar_equdif_ffi_trajectory_release(&tr)==VMAR_EQUDIF_OK && !tr);
    assert(vmar_equdif_ffi_trajectory_release(&tr)==VMAR_EQUDIF_OK);
    assert(vmar_equdif_ffi_problem_release(&p)==VMAR_EQUDIF_OK && !p);

    vmar_equdif_formal_problem_v1 f={0};
    f.struct_size=(uint32_t)sizeof f;
    f.contract_version=1;
    f.family=VMAR_EQUDIF_FORMAL_EDITABLE;
    f.a="1+x^2";f.b="x";f.c="1";f.g="(x^2+x+2)*exp(x)";
    f.x0=0;f.y0=1;f.dy0=1;f.x1=2;f.reference="exp";
    assert(vmar_equdif_ffi_problem_from_formal_v1(&f,&p)==VMAR_EQUDIF_OK);
    assert(vmar_equdif_ffi_integrate(p,2,200,&tr)==VMAR_EQUDIF_OK);
    assert(vmar_equdif_ffi_trajectory_info(tr,&n,&steps,&calls,&report)==VMAR_EQUDIF_OK);
    assert(n==2 && steps==200 && calls==800 && report==0);
    assert(vmar_equdif_ffi_trajectory_copy_state(tr,200,&t,y,12)==VMAR_EQUDIF_OK);
    assert(fabs(y[0]-exp(2))<1e-7);
    assert(vmar_equdif_ffi_trajectory_release(&tr)==VMAR_EQUDIF_OK);
    assert(vmar_equdif_ffi_problem_release(&p)==VMAR_EQUDIF_OK);

    f.contract_version=2;
    assert(vmar_equdif_ffi_problem_from_formal_v1(&f,&p)==VMAR_EQUDIF_INVALID_INPUT);
    assert(!p);
    f.contract_version=1;f.flags=1;
    assert(vmar_equdif_ffi_problem_from_formal_v1(&f,&p)==VMAR_EQUDIF_INVALID_INPUT);
    f.flags=0;f.a="system('echo no')";
    assert(vmar_equdif_ffi_problem_from_formal_v1(&f,&p)==VMAR_EQUDIF_GRAMMAR_ERROR);
    assert(!p);
    assert(vmar_equdif_ffi_problem_euler("y'=xy",0,2,.4,&p)==VMAR_EQUDIF_OK);
    void *occupied=p;
    assert(vmar_equdif_ffi_problem_euler("y'=xy",0,2,.4,&occupied)==VMAR_EQUDIF_INVALID_INPUT);
    assert(occupied==p);
    assert(vmar_equdif_ffi_integrate(p,1,8,&tr)==VMAR_EQUDIF_OK);
    assert(vmar_equdif_ffi_trajectory_info(tr,&n,&steps,&calls,&report)==VMAR_EQUDIF_OK);
    assert(n==1 && steps==8 && calls==8 && report==0);
    assert(vmar_equdif_ffi_trajectory_release(&tr)==VMAR_EQUDIF_OK);
    assert(vmar_equdif_ffi_problem_release(&p)==VMAR_EQUDIF_OK);
    puts("test_ffi PASS");
    return 0;
}
