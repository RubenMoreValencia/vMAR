/* EQ-F4: native FFI consumer of a parameterized damped ODE. */
#include "vmar_equdif/ffi.h"
#include <stdio.h>

int main(void) {
    const double zetas[3]={.15,1.0,1.5};
    for (int i=0;i<3;i++) {
        char b[64];
        if (snprintf(b,sizeof b,"%.17g",2*zetas[i])<=0) return 1;
        void *problem=NULL,*trace=NULL;
        int32_t st=vmar_equdif_ffi_problem_editable("1",b,"1","0",
            0,1,0,10,NULL,&problem);
        if (st==0) st=vmar_equdif_ffi_integrate(problem,2,500,&trace);
        if (st!=0) {
            fprintf(stderr,"error=%s\n",vmar_equdif_ffi_status_message(st));
            vmar_equdif_ffi_problem_release(&problem);
            return 1;
        }
        double x=0,u[2]={0};
        uint64_t k=0,integ=0,report=0;uint32_t dim=0;
        st=vmar_equdif_ffi_trajectory_info(trace,&dim,&k,&integ,&report);
        if (st==0) st=vmar_equdif_ffi_trajectory_copy_state(trace,k,&x,u,2);
        if (st==0) printf("zeta=%.2f x=%.1f y=%.9f energy=%.9g calls=%llu+%llu\n",
            zetas[i],x,u[0],.5*(u[0]*u[0]+u[1]*u[1]),
            (unsigned long long)integ,(unsigned long long)report);
        vmar_equdif_ffi_trajectory_release(&trace);
        vmar_equdif_ffi_problem_release(&problem);
        if (st!=0) return 1;
    }
    return 0;
}
