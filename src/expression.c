#include "internal.h"
#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

typedef struct eq_parser {
    const char *cursor;
    int depth;
    bool allow_y;
    vmar_equdif_status error;
    eq_expression *tree;
} eq_parser;

static void skip_ws(eq_parser *p) {
    while (isspace((unsigned char)*p->cursor)) ++p->cursor;
}

static int new_node(eq_parser *p, eq_operator op, int lhs, int rhs, double value) {
    if (p->error != VMAR_EQUDIF_OK) return -1;
    if (p->tree->count >= VMAR_EQUDIF_MAX_NODES) {
        p->error = VMAR_EQUDIF_LIMIT_EXCEEDED;
        return -1;
    }
    int idx = p->tree->count++;
    p->tree->nodes[idx] = (eq_node){.op=op,.lhs=lhs,.rhs=rhs,.value=value};
    return idx;
}

static int parse_sum(eq_parser *p);

static int parse_primary(eq_parser *p) {
    skip_ws(p);
    if (p->error != VMAR_EQUDIF_OK) return -1;
    if (++p->depth > 12) {
        p->error = VMAR_EQUDIF_LIMIT_EXCEEDED;
        --p->depth;
        return -1;
    }
    int result = -1;
    if (*p->cursor == '(') {
        ++p->cursor;
        result = parse_sum(p);
        skip_ws(p);
        if (*p->cursor != ')') p->error = VMAR_EQUDIF_GRAMMAR_ERROR;
        else ++p->cursor;
    } else if (isdigit((unsigned char)*p->cursor) || *p->cursor == '.') {
        const char *start = p->cursor;
        errno = 0;
        char *end = NULL;
        double value = strtod(start, &end);
        if (end == start || errno == ERANGE || !isfinite(value) || fabs(value) > 1e6) {
            p->error = VMAR_EQUDIF_GRAMMAR_ERROR;
        } else {
            p->cursor = end;
            result = new_node(p, EQ_NUM, -1, -1, value);
        }
    } else if (isalpha((unsigned char)*p->cursor) || *p->cursor == '_') {
        char name[16];
        size_t n = 0;
        while (isalnum((unsigned char)*p->cursor) || *p->cursor == '_') {
            if (n + 1 >= sizeof(name)) { p->error = VMAR_EQUDIF_GRAMMAR_ERROR; break; }
            name[n++] = *p->cursor++;
        }
        name[n] = '\0';
        if (p->error == VMAR_EQUDIF_OK) {
            if (strcmp(name,"x") == 0) result = new_node(p,EQ_X,-1,-1,0);
            else if (p->allow_y && strcmp(name,"y") == 0)
                result = new_node(p,EQ_Y,-1,-1,0);
            else if (p->allow_y && strcmp(name,"xy") == 0) {
                int x = new_node(p,EQ_X,-1,-1,0);
                int y = new_node(p,EQ_Y,-1,-1,0);
                result = new_node(p,EQ_MUL,x,y,0);
            } else if (strcmp(name,"sin") == 0 || strcmp(name,"cos") == 0 ||
                       strcmp(name,"exp") == 0) {
                skip_ws(p);
                if (*p->cursor != '(') p->error = VMAR_EQUDIF_GRAMMAR_ERROR;
                else {
                    ++p->cursor;
                    int arg = parse_sum(p);
                    skip_ws(p);
                    if (*p->cursor != ')') p->error = VMAR_EQUDIF_GRAMMAR_ERROR;
                    else ++p->cursor;
                    eq_operator op = strcmp(name,"sin") == 0 ? EQ_SIN :
                        strcmp(name,"cos") == 0 ? EQ_COS : EQ_EXP;
                    result = new_node(p,op,arg,-1,0);
                }
            } else p->error = VMAR_EQUDIF_GRAMMAR_ERROR;
        }
    } else p->error = VMAR_EQUDIF_GRAMMAR_ERROR;
    --p->depth;
    return result;
}

/* Power is allowed only with an actual literal integer exponent 0..3.
 * This mirrors the bounded R AST and deliberately rejects x^(1+1). */
static int parse_power(eq_parser *p) {
    int base = parse_primary(p);
    skip_ws(p);
    if (p->error == VMAR_EQUDIF_OK && *p->cursor == '^') {
        ++p->cursor;
        skip_ws(p);
        if (!isdigit((unsigned char)*p->cursor)) {
            p->error = VMAR_EQUDIF_GRAMMAR_ERROR;
            return -1;
        }
        errno = 0;
        char *end = NULL;
        double exponent = strtod(p->cursor,&end);
        if (end == p->cursor || errno == ERANGE || !isfinite(exponent) ||
            exponent != floor(exponent) || exponent < 0 || exponent > 3) {
            p->error = VMAR_EQUDIF_GRAMMAR_ERROR;
            return -1;
        }
        p->cursor = end;
        int value = new_node(p,EQ_NUM,-1,-1,exponent);
        base = new_node(p,EQ_POW,base,value,0);
    }
    return base;
}

static int parse_unary(eq_parser *p) {
    skip_ws(p);
    if (*p->cursor == '+' || *p->cursor == '-') {
        char sign = *p->cursor++;
        int a = parse_unary(p);
        return new_node(p,sign=='+' ? EQ_POS : EQ_NEG,a,-1,0);
    }
    return parse_power(p);
}

static int parse_product(eq_parser *p) {
    int lhs = parse_unary(p);
    for (;;) {
        skip_ws(p);
        if (*p->cursor != '*' && *p->cursor != '/') break;
        char op = *p->cursor++;
        int rhs = parse_unary(p);
        lhs = new_node(p,op=='*'?EQ_MUL:EQ_DIV,lhs,rhs,0);
    }
    return lhs;
}

static int parse_sum(eq_parser *p) {
    int lhs = parse_product(p);
    for (;;) {
        skip_ws(p);
        if (*p->cursor != '+' && *p->cursor != '-') break;
        char op = *p->cursor++;
        int rhs = parse_product(p);
        lhs = new_node(p,op=='+'?EQ_ADD:EQ_SUB,lhs,rhs,0);
    }
    return lhs;
}

vmar_equdif_status eq_expression_parse(const char *source, bool allow_y,
                                        eq_expression *out) {
    if (!source || !out) return VMAR_EQUDIF_INVALID_INPUT;
    size_t length = strlen(source);
    if (length == 0 || length > 160) return VMAR_EQUDIF_GRAMMAR_ERROR;
    eq_expression candidate = {0};
    eq_parser p = {.cursor=source,.depth=0,.allow_y=allow_y,
                   .error=VMAR_EQUDIF_OK,.tree=&candidate};
    candidate.root = parse_sum(&p);
    skip_ws(&p);
    if (p.error != VMAR_EQUDIF_OK) return p.error;
    if (*p.cursor != '\0' || candidate.root < 0)
        return VMAR_EQUDIF_GRAMMAR_ERROR;
    *out = candidate;
    return VMAR_EQUDIF_OK;
}

static vmar_equdif_status eval_node(const eq_expression *expr, int idx,
                                    double x, double y, double *out) {
    if (idx < 0 || idx >= expr->count) return VMAR_EQUDIF_GRAMMAR_ERROR;
    const eq_node *n = &expr->nodes[idx];
    double a = 0, b = 0;
    vmar_equdif_status status;
    if (n->op == EQ_NUM) { *out = n->value; return VMAR_EQUDIF_OK; }
    if (n->op == EQ_X) { *out = x; return VMAR_EQUDIF_OK; }
    if (n->op == EQ_Y) { *out = y; return VMAR_EQUDIF_OK; }
    status = eval_node(expr,n->lhs,x,y,&a);
    if (status != VMAR_EQUDIF_OK) return status;
    if (n->op == EQ_ADD || n->op == EQ_SUB || n->op == EQ_MUL ||
        n->op == EQ_DIV || n->op == EQ_POW) {
        status = eval_node(expr,n->rhs,x,y,&b);
        if (status != VMAR_EQUDIF_OK) return status;
    }
    switch (n->op) {
        case EQ_ADD: *out = a+b; break;
        case EQ_SUB: *out = a-b; break;
        case EQ_MUL: *out = a*b; break;
        case EQ_DIV:
            if (fabs(b)<1e-12) return VMAR_EQUDIF_SINGULAR_COEFFICIENT;
            *out = a/b; break;
        case EQ_POW: *out = pow(a,b); break;
        case EQ_POS: *out = a; break;
        case EQ_NEG: *out = -a; break;
        case EQ_SIN: *out = sin(a); break;
        case EQ_COS: *out = cos(a); break;
        case EQ_EXP: *out = exp(a); break;
        default: return VMAR_EQUDIF_GRAMMAR_ERROR;
    }
    return isfinite(*out) ? VMAR_EQUDIF_OK : VMAR_EQUDIF_NONFINITE_VALUE;
}

vmar_equdif_status eq_expression_eval(const eq_expression *expr, double x,
                                       double y, double *out) {
    if (!expr || !out || !isfinite(x) || !isfinite(y))
        return VMAR_EQUDIF_INVALID_INPUT;
    return eval_node(expr,expr->root,x,y,out);
}
