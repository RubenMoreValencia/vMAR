#ifndef VMAR_EQUDIF_INTERNAL_H
#define VMAR_EQUDIF_INTERNAL_H

#include "vmar_equdif/equdif.h"
#include <stdbool.h>
#include <stddef.h>

enum { VMAR_EQUDIF_MAX_ORDER = 12, VMAR_EQUDIF_MAX_NODES = 40 };

typedef enum eq_operator {
    EQ_NUM, EQ_X, EQ_Y, EQ_ADD, EQ_SUB, EQ_MUL, EQ_DIV, EQ_POW,
    EQ_POS, EQ_NEG, EQ_SIN, EQ_COS, EQ_EXP
} eq_operator;

typedef struct eq_node {
    eq_operator op;
    int lhs;
    int rhs;
    double value;
} eq_node;

typedef struct eq_expression {
    eq_node nodes[VMAR_EQUDIF_MAX_NODES];
    int count;
    int root;
} eq_expression;

typedef enum eq_family { EQ_EULER, EQ_ORDER_N, EQ_EDITABLE, EQ_STATE_SPACE } eq_family;

typedef struct eq_state_space {
    uint32_t nx, nu, ny;
    double *a, *b, *c, *d;
    double *initial;
} eq_state_space;

struct vmar_equdif_problem {
    eq_family family;
    uint32_t dimension;
    double x0;
    double x1;
    double initial[VMAR_EQUDIF_MAX_ORDER];
    double coefficients[VMAR_EQUDIF_MAX_ORDER + 1];
    double forcing;
    eq_expression euler_rhs;
    eq_expression functions[4]; /* a, b, c, g */
    eq_state_space *state_space;
};

struct vmar_equdif_trajectory {
    uint64_t steps;
    uint32_t dimension;
    uint64_t field_integration;
    uint64_t field_reporting;
    double *coordinates; /* steps+1 */
    double *states; /* (steps+1) * dimension, row major */
};

vmar_equdif_status eq_expression_parse(const char *source, bool allow_y,
                                        eq_expression *out);
vmar_equdif_status eq_expression_eval(const eq_expression *expr, double x,
                                       double y, double *out);
vmar_equdif_status eq_problem_field(const vmar_equdif_problem *problem,
                                    double x, const double *u, double *rate);
vmar_equdif_status eq_editable_reference_check(
    const vmar_equdif_problem *problem, const char *reference);
void eq_state_space_free(eq_state_space *state_space);
vmar_equdif_status eq_state_space_field_input(
    const vmar_equdif_problem *problem,const double *state,const double *input,
    double *derivative);

#endif
