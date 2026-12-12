#include "vmar_equdif/ffi.h"
#include "vmar_equdif/equdif.h"
#include <stddef.h>

uint32_t vmar_equdif_ffi_abi_version(void) {
    return (VMAR_EQUDIF_FFI_ABI_MAJOR<<16) | VMAR_EQUDIF_FFI_ABI_MINOR;
}
uint32_t vmar_equdif_ffi_kernel_api_version(void) {
    return vmar_equdif_api_version();
}
uint32_t vmar_equdif_ffi_features(void) {
    return VMAR_EQUDIF_FFI_EULER | VMAR_EQUDIF_FFI_ORDER_N |
        VMAR_EQUDIF_FFI_EDITABLE | VMAR_EQUDIF_FFI_RK4 |
        VMAR_EQUDIF_FFI_FIELD_COUNTERS | VMAR_EQUDIF_FFI_FORMAL_V1 |
        VMAR_EQUDIF_FFI_STATE_SPACE;
}
uint32_t vmar_equdif_ffi_pointer_width(void) {
    return (uint32_t)(sizeof(void *)*8u);
}
const char *vmar_equdif_ffi_status_message(int32_t status) {
    return vmar_equdif_status_message((vmar_equdif_status)status);
}

static int32_t check_output(void **out) {
    if (!out || *out) return VMAR_EQUDIF_INVALID_INPUT;
    return VMAR_EQUDIF_OK;
}

int32_t vmar_equdif_ffi_problem_euler(const char *eq,
                                     double x0,double y0,double x1,void **out) {
    if (check_output(out)!=VMAR_EQUDIF_OK) return VMAR_EQUDIF_INVALID_INPUT;
    vmar_equdif_problem *p=NULL;
    vmar_equdif_status st=vmar_equdif_problem_euler(eq,x0,y0,x1,&p);
    if (st==VMAR_EQUDIF_OK) *out=p;
    return (int32_t)st;
}
int32_t vmar_equdif_ffi_problem_order_n(const char *eq,
                                        const char *conditions,double x1,void **out) {
    if (check_output(out)!=VMAR_EQUDIF_OK) return VMAR_EQUDIF_INVALID_INPUT;
    vmar_equdif_problem *p=NULL;
    vmar_equdif_status st=vmar_equdif_problem_order_n(eq,conditions,x1,&p);
    if (st==VMAR_EQUDIF_OK) *out=p;
    return (int32_t)st;
}
int32_t vmar_equdif_ffi_problem_editable(const char *a,const char *b,
    const char *c,const char *g,double x0,double y0,double dy0,double x1,
    const char *reference,void **out) {
    if (check_output(out)!=VMAR_EQUDIF_OK) return VMAR_EQUDIF_INVALID_INPUT;
    vmar_equdif_problem *p=NULL;
    vmar_equdif_status st=vmar_equdif_problem_editable(
        a,b,c,g,x0,y0,dy0,x1,reference,&p);
    if (st==VMAR_EQUDIF_OK) *out=p;
    return (int32_t)st;
}

int32_t vmar_equdif_ffi_problem_state_space(uint32_t nx,uint32_t nu,uint32_t ny,
    const double *a,const double *b,const double *c,const double *d,
    double t0,const double *initial,double t1,void **out) {
    if (check_output(out)!=VMAR_EQUDIF_OK) return VMAR_EQUDIF_INVALID_INPUT;
    vmar_equdif_problem *p=NULL;
    vmar_equdif_status st=vmar_equdif_problem_state_space(nx,nu,ny,a,b,c,d,
        t0,initial,t1,&p);
    if (st==VMAR_EQUDIF_OK) *out=p;
    return (int32_t)st;
}
int32_t vmar_equdif_ffi_state_space_field(const void *problem,double t,
    const double *state,const double *input,double *derivative,uint32_t capacity) {
    return (int32_t)vmar_equdif_state_space_field(problem,t,state,input,derivative,capacity);
}
int32_t vmar_equdif_ffi_state_space_output(const void *problem,double t,
    const double *state,const double *input,double *output,uint32_t capacity) {
    return (int32_t)vmar_equdif_state_space_output(problem,t,state,input,output,capacity);
}

int32_t vmar_equdif_ffi_problem_from_formal_v1(
    const vmar_equdif_formal_problem_v1 *formal, void **out) {
    if (check_output(out)!=VMAR_EQUDIF_OK || !formal)
        return VMAR_EQUDIF_INVALID_INPUT;
    if (formal->struct_size<sizeof(*formal) || formal->contract_version!=1u ||
        formal->flags!=0u) return VMAR_EQUDIF_INVALID_INPUT;
    if (formal->family==VMAR_EQUDIF_FORMAL_EULER)
        return vmar_equdif_ffi_problem_euler(
            formal->equation,formal->x0,formal->y0,formal->x1,out);
    if (formal->family==VMAR_EQUDIF_FORMAL_ORDER_N)
        return vmar_equdif_ffi_problem_order_n(
            formal->equation,formal->conditions,formal->x1,out);
    if (formal->family==VMAR_EQUDIF_FORMAL_EDITABLE)
        return vmar_equdif_ffi_problem_editable(
            formal->a,formal->b,formal->c,formal->g,formal->x0,formal->y0,
            formal->dy0,formal->x1,formal->reference,out);
    return VMAR_EQUDIF_UNSUPPORTED_FAMILY;
}

int32_t vmar_equdif_ffi_problem_info(const void *problem,
    uint32_t *dimension,double *x0,double *x1) {
    if (!problem || !dimension || !x0 || !x1) return VMAR_EQUDIF_INVALID_INPUT;
    *dimension=vmar_equdif_problem_dimension(problem);
    *x0=vmar_equdif_problem_x0(problem);
    *x1=vmar_equdif_problem_x1(problem);
    return VMAR_EQUDIF_OK;
}
int32_t vmar_equdif_ffi_problem_copy_initial(const void *problem,
    double *out,uint32_t capacity) {
    return vmar_equdif_problem_initial(problem,out,capacity);
}
int32_t vmar_equdif_ffi_problem_release(void **problem) {
    if (!problem) return VMAR_EQUDIF_INVALID_INPUT;
    if (*problem) vmar_equdif_problem_free(*problem);
    *problem=NULL;
    return VMAR_EQUDIF_OK;
}

int32_t vmar_equdif_ffi_integrate(const void *problem,int32_t method,
                                    uint64_t steps,void **out) {
    if (check_output(out)!=VMAR_EQUDIF_OK || !problem)
        return VMAR_EQUDIF_INVALID_INPUT;
    vmar_equdif_trajectory *tr=NULL;
    vmar_equdif_status st=vmar_equdif_integrate(problem,
        (vmar_equdif_method)method,steps,&tr);
    if (st==VMAR_EQUDIF_OK) *out=tr;
    return (int32_t)st;
}
int32_t vmar_equdif_ffi_trajectory_info(const void *trajectory,
    uint32_t *dimension,uint64_t *steps,uint64_t *integration_calls,
    uint64_t *reporting_calls) {
    if (!trajectory || !dimension || !steps || !integration_calls || !reporting_calls)
        return VMAR_EQUDIF_INVALID_INPUT;
    *dimension=vmar_equdif_trajectory_dimension(trajectory);
    *steps=vmar_equdif_trajectory_steps(trajectory);
    *integration_calls=vmar_equdif_trajectory_field_calls_integration(trajectory);
    *reporting_calls=vmar_equdif_trajectory_field_calls_reporting(trajectory);
    return VMAR_EQUDIF_OK;
}
int32_t vmar_equdif_ffi_trajectory_copy_state(const void *trajectory,
    uint64_t index,double *x,double *out,uint32_t capacity) {
    return vmar_equdif_trajectory_state(trajectory,index,x,out,capacity);
}
int32_t vmar_equdif_ffi_trajectory_release(void **trajectory) {
    if (!trajectory) return VMAR_EQUDIF_INVALID_INPUT;
    if (*trajectory) vmar_equdif_trajectory_free(*trajectory);
    *trajectory=NULL;
    return VMAR_EQUDIF_OK;
}
