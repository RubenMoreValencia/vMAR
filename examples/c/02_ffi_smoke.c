#include "vmar_equdif/ffi.h"
#include <stdio.h>

int main(void) {
    void *problem=NULL,*traj=NULL;
    int32_t st=vmar_equdif_ffi_problem_order_n("y'''+3*y''+3*y'+y=0",
        "y(0)=1;y'(0)=-1;y''(0)=1",2,&problem);
    if (st==0) st=vmar_equdif_ffi_integrate(problem,2,80,&traj);
    if (st!=0) {
        fprintf(stderr,"ffi error=%s\n",vmar_equdif_ffi_status_message(st));
        vmar_equdif_ffi_problem_release(&problem);
        return 1;
    }
    double x=0,state[3];
    st=vmar_equdif_ffi_trajectory_copy_state(traj,80,&x,state,3);
    if (st==0) printf("ffi_abi=%u.%u features=%u x=%.2f y=%.9f\n",
        vmar_equdif_ffi_abi_version()>>16,
        vmar_equdif_ffi_abi_version()&65535u,
        vmar_equdif_ffi_features(),x,state[0]);
    vmar_equdif_ffi_trajectory_release(&traj);
    vmar_equdif_ffi_problem_release(&problem);
    return st==0 ? 0:1;
}
