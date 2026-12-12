#ifndef VMAR_STEP_OBSERVATION_H
#define VMAR_STEP_OBSERVATION_H

#include "vmar/vmar.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Result of one numerical proposal. A valid proposal is not a controller
 * acceptance or a committed state transition; the caller decides whether to
 * record/commit next_state. */
typedef struct vmar_step_observation {
    vmar_status status;
    int proposal_valid;
    size_t field_evaluations;
    double time;
    double proposed_time;
    double step;
} vmar_step_observation;

/* Evaluate one Euler/RK4 proposal and report the number of actual field calls,
 * including calls made before a callback/numerical failure. On failure,
 * next_state is unchanged. This function never mutates state or commits time.
 *
 * Buffers state, next_state, workspace, and observation must be disjoint;
 * field callbacks must not mutate caller buffers. Workspace sizing and
 * numerical semantics are exactly those of vmar_step(). The caller owns all
 * storage and decides whether a successful candidate is confirmed. */
vmar_status vmar_step_observe(vmar_integrator method, double time, double step,
                              vmar_field_fn field, void *context,
                              const double *state, size_t dimension,
                              double *workspace, size_t workspace_doubles,
                              double *next_state,
                              vmar_step_observation *observation);

#ifdef __cplusplus
}
#endif

#endif
