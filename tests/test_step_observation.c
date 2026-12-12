#include "vmar/step_observation.h"

#include <math.h>
#include <stdio.h>

static int checks, failures;
#define CHECK(x) do { ++checks; if (!(x)) { ++failures; \
  fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #x); } } while (0)

typedef struct { size_t calls; size_t fail_on; int nonfinite; } context_t;

static vmar_status decay(double time, const double *state, size_t n,
                         double *derivative, void *opaque) {
    (void)time;
    context_t *ctx = opaque;
    ++ctx->calls;
    if (ctx->fail_on && ctx->calls == ctx->fail_on) return VMAR_ERR_FIELD;
    for (size_t i = 0; i < n; ++i)
        derivative[i] = ctx->nonfinite ? NAN : -state[i];
    return VMAR_OK;
}

int main(void) {
    double state = 1.0, candidate = -77.0, work[5];
    vmar_step_observation report;
    context_t ctx = {0};

    CHECK(vmar_step_observe(VMAR_RK4, 0.2, 0.1, decay, &ctx, &state, 1,
                            work, 5, &candidate, &report) == VMAR_OK);
    CHECK(report.status == VMAR_OK && report.proposal_valid == 1);
    CHECK(report.field_evaluations == 4 && ctx.calls == 4);
    CHECK(report.time == 0.2 && fabs(report.proposed_time - 0.3) < 1.0e-15 && report.step == 0.1);
    CHECK(state == 1.0); /* Proposal is distinct from confirmation. */
    CHECK(fabs(candidate - exp(-0.1)) < 1.0e-6);

    candidate = -77.0; ctx = (context_t){.fail_on = 3};
    CHECK(vmar_step_observe(VMAR_RK4, 0.2, 0.1, decay, &ctx, &state, 1,
                            work, 5, &candidate, &report) == VMAR_ERR_FIELD);
    CHECK(report.status == VMAR_ERR_FIELD && report.proposal_valid == 0);
    CHECK(report.field_evaluations == 3 && ctx.calls == 3);
    CHECK(candidate == -77.0 && state == 1.0);

    ctx = (context_t){.nonfinite = 1};
    CHECK(vmar_step_observe(VMAR_EULER, 0, 0.1, decay, &ctx, &state, 1,
                            work, 1, &candidate, &report) == VMAR_ERR_NUMERIC);
    CHECK(report.field_evaluations == 1 && report.proposal_valid == 0);
    CHECK(candidate == -77.0 && state == 1.0);

    ctx = (context_t){0};
    CHECK(vmar_step_observe(VMAR_EULER, 1.0e308, 1.0e308, decay, &ctx,
                            &state, 1, work, 1, &candidate, &report) == VMAR_ERR_NUMERIC);
    CHECK(report.status == VMAR_ERR_NUMERIC && report.field_evaluations == 0);
    CHECK(candidate == -77.0 && state == 1.0);

    CHECK(vmar_step_observe(VMAR_EULER, 0, 0.1, decay, &ctx, &state, 1,
                            work, 1, &state, &report) == VMAR_ERR_ARGUMENT);
    CHECK(report.proposal_valid == 0 && state == 1.0);
    printf("vMAR step observation contracts: %d assertions, %d failures\n",
           checks, failures);
    return failures != 0;
}
