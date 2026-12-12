#ifndef VMAR_EQUDIF_FFI_H
#define VMAR_EQUDIF_FFI_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* EQ-F3 ABI 1.0. Only integers, doubles, borrowed UTF-8 byte strings,
 * opaque handles, and caller-owned output buffers cross this boundary. */
#define VMAR_EQUDIF_FFI_ABI_MAJOR UINT32_C(1)
#define VMAR_EQUDIF_FFI_ABI_MINOR UINT32_C(0)

enum {
    VMAR_EQUDIF_FFI_EULER = 1u,
    VMAR_EQUDIF_FFI_ORDER_N = 2u,
    VMAR_EQUDIF_FFI_EDITABLE = 4u,
    VMAR_EQUDIF_FFI_RK4 = 8u,
    VMAR_EQUDIF_FFI_FIELD_COUNTERS = 16u,
    VMAR_EQUDIF_FFI_FORMAL_V1 = 32u,
    VMAR_EQUDIF_FFI_STATE_SPACE = 64u
};

typedef enum vmar_equdif_ffi_family {
    VMAR_EQUDIF_FORMAL_EULER = 1,
    VMAR_EQUDIF_FORMAL_ORDER_N = 2,
    VMAR_EQUDIF_FORMAL_EDITABLE = 3
} vmar_equdif_ffi_family;

/* FormalProblem.v1: no dependency on Lexico/PLN/R or their ABI.
 * All strings are borrowed only during create; not stored in a problem.
 * For EULER: equation, x0, y0, x1.
 * For ORDER_N: equation, conditions, x1; x0 is inferred from conditions.
 * For EDITABLE: a,b,c,g,x0,y0,dy0,x1; reference may be NULL.
 * Source producers retain any semantic provenance outside the native model.
 * struct_size must be >= sizeof(vmar_equdif_formal_problem_v1).
 * contract_version must equal 1; flags and reserved must equal 0. */
typedef struct vmar_equdif_formal_problem_v1 {
    uint32_t struct_size;
    uint32_t contract_version;
    uint32_t family;
    uint32_t flags;
    double x0;
    double y0;
    double dy0;
    double x1;
    const char *equation;
    const char *conditions;
    const char *a;
    const char *b;
    const char *c;
    const char *g;
    const char *reference;
} vmar_equdif_formal_problem_v1;

uint32_t vmar_equdif_ffi_abi_version(void);
uint32_t vmar_equdif_ffi_kernel_api_version(void);
uint32_t vmar_equdif_ffi_features(void);
uint32_t vmar_equdif_ffi_pointer_width(void);
const char *vmar_equdif_ffi_status_message(int32_t status);

/* On entry, *out must be NULL. On error, *out is unchanged.
 * A successful handle must be released exactly once; release is idempotent
 * when the caller's pointer has already been set to NULL. */
int32_t vmar_equdif_ffi_problem_euler(const char *equation,
    double x0, double y0, double x1, void **out);
int32_t vmar_equdif_ffi_problem_order_n(const char *equation,
    const char *conditions, double x1, void **out);
int32_t vmar_equdif_ffi_problem_editable(const char *a, const char *b,
    const char *c, const char *g, double x0, double y0, double dy0,
    double x1, const char *reference, void **out);
/* EQ-H01/H02 additive surface; matrices/schedules are row-major and copied. */
int32_t vmar_equdif_ffi_problem_state_space(uint32_t nx,uint32_t nu,uint32_t ny,
    const double *a,const double *b,const double *c,const double *d,
    double t0,const double *initial,double t1,void **out);
int32_t vmar_equdif_ffi_state_space_field(const void *problem,double t,
    const double *state,const double *input,double *derivative,uint32_t capacity);
int32_t vmar_equdif_ffi_state_space_output(const void *problem,double t,
    const double *state,const double *input,double *output,uint32_t capacity);
int32_t vmar_equdif_ffi_problem_from_formal_v1(
    const vmar_equdif_formal_problem_v1 *formal, void **out);

int32_t vmar_equdif_ffi_problem_info(const void *problem,
    uint32_t *dimension, double *x0, double *x1);
int32_t vmar_equdif_ffi_problem_copy_initial(const void *problem,
    double *output, uint32_t capacity);
int32_t vmar_equdif_ffi_problem_release(void **problem);

/* method: 1 EULER_EXPLICIT, 2 RK4_CLASSICAL. */
int32_t vmar_equdif_ffi_integrate(const void *problem,
    int32_t method, uint64_t steps, void **out);
int32_t vmar_equdif_ffi_trajectory_info(const void *trajectory,
    uint32_t *dimension, uint64_t *steps,
    uint64_t *integration_calls, uint64_t *reporting_calls);
int32_t vmar_equdif_ffi_trajectory_copy_state(const void *trajectory,
    uint64_t index, double *x, double *out, uint32_t capacity);
int32_t vmar_equdif_ffi_trajectory_release(void **trajectory);

#ifdef __cplusplus
}
#endif

#endif
