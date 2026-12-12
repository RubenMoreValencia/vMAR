#include "vmar/step_observation.h"

#include <math.h>

typedef struct vmar_counted_field {
    vmar_field_fn field;
    void *context;
    size_t evaluations;
} vmar_counted_field;

static vmar_status vmar_count_field(double time, const double *state,
                                    size_t dimension, double *derivative,
                                    void *context) {
    vmar_counted_field *counter = context;
    ++counter->evaluations;
    return counter->field(time, state, dimension, derivative,
                          counter->context);
}

vmar_status vmar_step_observe(vmar_integrator method, double time, double step,
                              vmar_field_fn field, void *context,
                              const double *state, size_t dimension,
                              double *workspace, size_t workspace_doubles,
                              double *next_state,
                              vmar_step_observation *observation) {
    if (observation == NULL) return VMAR_ERR_ARGUMENT;

    vmar_step_observation result = {
        .status = VMAR_ERR_ARGUMENT,
        .proposal_valid = 0,
        .field_evaluations = 0,
        .time = time,
        .proposed_time = time,
        .step = step
    };

    if (field == NULL || state == NULL || workspace == NULL ||
        next_state == NULL || next_state == state || !isfinite(time) ||
        !isfinite(step) || step <= 0.0) {
        *observation = result;
        return result.status;
    }
    result.proposed_time = time + step;
    if (!isfinite(result.proposed_time)) {
        result.status = VMAR_ERR_NUMERIC;
        *observation = result;
        return result.status;
    }

    vmar_counted_field counter = {field, context, 0};
    result.status = vmar_step(method, time, step, vmar_count_field, &counter,
                              state, dimension, workspace, workspace_doubles,
                              next_state);
    result.field_evaluations = counter.evaluations;
    result.proposal_valid = result.status == VMAR_OK;
    *observation = result;
    return result.status;
}
