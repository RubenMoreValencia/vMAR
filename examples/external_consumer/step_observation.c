#include <vmar/step_observation.h>

#include <math.h>
#include <stdio.h>

static vmar_status field(double t, const double *x, size_t n,
                         double *dx, void *context) {
    (void)t;
    size_t *calls = context;
    ++*calls;
    for (size_t i = 0; i < n; ++i) dx[i] = -x[i];
    return VMAR_OK;
}

int main(void) {
    double initial = 1.0, candidate = 0.0, workspace[5];
    size_t calls = 0;
    vmar_step_observation receipt;
    vmar_status status = vmar_step_observe(VMAR_RK4, 0.0, 0.1, field,
        &calls, &initial, 1, workspace, 5, &candidate, &receipt);
    if (status != VMAR_OK || !receipt.proposal_valid ||
        receipt.field_evaluations != 4 || calls != 4 || initial != 1.0 ||
        !isfinite(candidate)) return 1;
    printf("installed vMAR 0.2.0 proposal observer PASS; evaluations=%zu\n",
           receipt.field_evaluations);
    return 0;
}
