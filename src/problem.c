#include "internal.h"
#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

uint32_t vmar_equdif_api_version(void) {
    return (VMAR_EQUDIF_API_VERSION_MAJOR << 16) | VMAR_EQUDIF_API_VERSION_MINOR;
}

const char *vmar_equdif_status_message(vmar_equdif_status status) {
    switch (status) {
        case VMAR_EQUDIF_OK: return "ok";
        case VMAR_EQUDIF_INVALID_INPUT: return "invalid_input";
        case VMAR_EQUDIF_GRAMMAR_ERROR: return "grammar_error";
        case VMAR_EQUDIF_UNSUPPORTED_FAMILY: return "unsupported_family";
        case VMAR_EQUDIF_OUT_OF_DOMAIN: return "out_of_domain";
        case VMAR_EQUDIF_SINGULAR_COEFFICIENT: return "singular_coefficient";
        case VMAR_EQUDIF_NONFINITE_VALUE: return "nonfinite_value";
        case VMAR_EQUDIF_LIMIT_EXCEEDED: return "limit_exceeded";
        case VMAR_EQUDIF_REFERENCE_MISMATCH: return "reference_mismatch";
        case VMAR_EQUDIF_ALLOCATION_ERROR: return "allocation_error";
    }
    return "unknown_error";
}

static vmar_equdif_status install_problem(const vmar_equdif_problem *src,
                                          vmar_equdif_problem **out) {
    vmar_equdif_problem *p = malloc(sizeof(*p));
    if (!p) return VMAR_EQUDIF_ALLOCATION_ERROR;
    *p = *src;
    *out = p;
    return VMAR_EQUDIF_OK;
}

void vmar_equdif_problem_free(vmar_equdif_problem *p) {
    if (!p) return;
    eq_state_space_free(p->state_space);
    free(p);
}

uint32_t vmar_equdif_problem_dimension(const vmar_equdif_problem *p) {
    return p ? p->dimension : 0;
}
double vmar_equdif_problem_x0(const vmar_equdif_problem *p) {
    return p ? p->x0 : NAN;
}
double vmar_equdif_problem_x1(const vmar_equdif_problem *p) {
    return p ? p->x1 : NAN;
}
vmar_equdif_status vmar_equdif_problem_initial(const vmar_equdif_problem *p,
                                                double *out, uint32_t cap) {
    if (!p || !out || cap < p->dimension) return VMAR_EQUDIF_INVALID_INPUT;
    if (p->family==EQ_STATE_SPACE)
        memcpy(out,p->state_space->initial,p->dimension*sizeof(double));
    else
        memcpy(out,p->initial,p->dimension*sizeof(double));
    return VMAR_EQUDIF_OK;
}

/* R F1 first-order explicit route. Parse the expression, never execute it. */
vmar_equdif_status vmar_equdif_problem_euler(const char *equation,
                                             double x0,double y0,double x1,
                                             vmar_equdif_problem **out) {
    if (!equation || !out || !isfinite(x0) || !isfinite(x1) || !isfinite(y0))
        return VMAR_EQUDIF_INVALID_INPUT;
    if (!(x1 > x0)) return VMAR_EQUDIF_OUT_OF_DOMAIN;
    char source[256];
    size_t n = 0;
    for (const char *p=equation; *p; ++p) {
        if (isspace((unsigned char)*p)) continue;
        if (n + 1 >= sizeof(source)) return VMAR_EQUDIF_LIMIT_EXCEEDED;
        source[n++] = *p;
    }
    source[n] = '\0';
    if (strncmp(source,"y'=",3) != 0) return VMAR_EQUDIF_UNSUPPORTED_FAMILY;
    vmar_equdif_problem candidate = {0};
    vmar_equdif_status st = eq_expression_parse(source+3,true,&candidate.euler_rhs);
    if (st != VMAR_EQUDIF_OK) return st;
    candidate.family = EQ_EULER;
    candidate.dimension = 1;
    candidate.x0=x0;candidate.x1=x1;candidate.initial[0]=y0;
    return install_problem(&candidate,out);
}

static bool parse_decimal(const char **cursor,double *value) {
    const char *p=*cursor;
    if (!isdigit((unsigned char)*p) &&
        !(*p=='.' && isdigit((unsigned char)p[1]))) return false;
    const char *start=p;
    while (isdigit((unsigned char)*p)) ++p;
    if (*p=='.') {
        ++p;
        while (isdigit((unsigned char)*p)) ++p;
    }
    size_t len=(size_t)(p-start);
    if (len==0 || len>80) return false;
    char buf[81];
    memcpy(buf,start,len);buf[len]='\0';
    char *end=NULL;
    *value=strtod(buf,&end);
    if (!end || *end!='\0' || !isfinite(*value)) return false;
    *cursor=p;
    return true;
}

static bool parse_derivative(const char **cursor,int *order) {
    const char *p=*cursor;
    if (*p!='y') return false;
    ++p;
    int k=0;
    if (*p=='\'') {
        do {++k;++p;} while (*p=='\'' && k<=12);
    } else if (*p=='^') {
        ++p;
        if (*p++!='(') return false;
        if (!isdigit((unsigned char)*p)) return false;
        int numeral=0;
        while (isdigit((unsigned char)*p)) {
            numeral=numeral*10 + (*p++-'0');
            if (numeral>12) return false;
        }
        if (*p++!=')' || numeral<1) return false;
        k=numeral;
    }
    if (k>12) return false;
    *order=k;*cursor=p;
    return true;
}

static bool parse_equation_side(const char *side, double coeff[13],
                                double *constant) {
    memset(coeff,0,13*sizeof(double));
    *constant=0;
    const char *p=side;
    if (!*p) return false;
    while (*p) {
        int sign=1;
        if (*p=='+') ++p;
        else if (*p=='-') {sign=-1;++p;}
        if (!*p) return false;
        double number=1;
        bool has_number=parse_decimal(&p,&number);
        if (has_number && *p=='*') ++p;
        int order=0;
        if (*p=='y') {
            if (!parse_derivative(&p,&order)) return false;
            coeff[order] += sign*number;
        } else if (has_number) *constant += sign*number;
        else return false;
        if (*p!='\0' && *p!='+' && *p!='-') return false;
    }
    for (size_t i=0;i<13;i++) if (!isfinite(coeff[i])) return false;
    return isfinite(*constant);
}

static bool parse_condition(const char *txt,int *order,double *x0,double *value) {
    const char *p=txt;
    if (!parse_derivative(&p,order) || *p++!='(') return false;
    int sign=1;
    if (*p=='+') ++p;
    else if (*p=='-') {sign=-1;++p;}
    if (!parse_decimal(&p,x0)) return false;
    *x0 *= sign;
    if (*p++!=')' || *p++!='=') return false;
    sign=1;
    if (*p=='+') ++p;
    else if (*p=='-') {sign=-1;++p;}
    if (!parse_decimal(&p,value) || *p!='\0') return false;
    *value *= sign;
    return isfinite(*x0) && isfinite(*value);
}

vmar_equdif_status vmar_equdif_problem_order_n(const char *equation,
                                                const char *conditions,double x1,
                                                vmar_equdif_problem **out) {
    if (!equation || !conditions || !out || !isfinite(x1))
        return VMAR_EQUDIF_INVALID_INPUT;
    size_t input_len=strlen(equation);
    if (input_len==0 || input_len>4096) return VMAR_EQUDIF_GRAMMAR_ERROR;
    char source[4097];size_t n=0;
    for (const char *p=equation;*p;++p)
        if (!isspace((unsigned char)*p)) source[n++]=*p;
    source[n]='\0';
    char *equality=strchr(source,'=');
    if (!equality || strchr(equality+1,'=')) return VMAR_EQUDIF_GRAMMAR_ERROR;
    *equality='\0';
    double lhs[13],rhs[13],lc=0,rc=0;
    if (!parse_equation_side(source,lhs,&lc) ||
        !parse_equation_side(equality+1,rhs,&rc))
        return VMAR_EQUDIF_GRAMMAR_ERROR;
    double original[13];int order=-1;
    for (int i=0;i<13;i++) {
        original[i]=lhs[i]-rhs[i];
        if (!isfinite(original[i])) return VMAR_EQUDIF_NONFINITE_VALUE;
        if (original[i]!=0) order=i;
    }
    if (order<2 || order>12) return VMAR_EQUDIF_UNSUPPORTED_FAMILY;
    double leading=original[order];
    if (leading==0) return VMAR_EQUDIF_SINGULAR_COEFFICIENT;

    if (strlen(conditions)>4096) return VMAR_EQUDIF_LIMIT_EXCEEDED;
    vmar_equdif_problem candidate={0};
    candidate.family=EQ_ORDER_N;candidate.dimension=(uint32_t)order;
    candidate.x1=x1;
    candidate.forcing=(rc-lc)/leading;
    for (int i=0;i<=order;i++) candidate.coefficients[i]=original[i]/leading;
    if (!isfinite(candidate.forcing)) return VMAR_EQUDIF_NONFINITE_VALUE;
    for (int i=0;i<=order;i++)
        if (!isfinite(candidate.coefficients[i])) return VMAR_EQUDIF_NONFINITE_VALUE;

    /* Normalize only whitespace in the CI source; semicolons keep the order. */
    char compact[4097];n=0;
    for (const char *p=conditions;*p;++p)
        if (!isspace((unsigned char)*p)) compact[n++]=*p;
    compact[n]='\0';
    int seen[VMAR_EQUDIF_MAX_ORDER]={0};
    int count=0;
    char *p=compact;
    while (*p) {
        char *sep=strchr(p,';');
        if (sep) *sep='\0';
        int derivative=-1;double at=0,val=0;
        if (!parse_condition(p,&derivative,&at,&val) || derivative>=order ||
            derivative<0 || seen[derivative]) return VMAR_EQUDIF_INVALID_INPUT;
        if (count==0) candidate.x0=at;
        if (fabs(at-candidate.x0)>1e-12) return VMAR_EQUDIF_INVALID_INPUT;
        seen[derivative]=1;candidate.initial[derivative]=val;++count;
        if (!sep) break;
        p=sep+1;
        if (!*p) return VMAR_EQUDIF_INVALID_INPUT;
    }
    if (count!=order) return VMAR_EQUDIF_INVALID_INPUT;
    if (!(x1>candidate.x0)) return VMAR_EQUDIF_OUT_OF_DOMAIN;
    return install_problem(&candidate,out);
}

static vmar_equdif_status editable_coefficients(const vmar_equdif_problem *p,
                                                 double x,double values[4]) {
    for (int j=0;j<4;j++) {
        vmar_equdif_status st=eq_expression_eval(&p->functions[j],x,0,&values[j]);
        if (st!=VMAR_EQUDIF_OK) return st;
    }
    if (fabs(values[0])<=1e-10) return VMAR_EQUDIF_SINGULAR_COEFFICIENT;
    return VMAR_EQUDIF_OK;
}

static vmar_equdif_status registered_reference(const char *reference,double x,
                                                double derivatives[3]) {
    if (strcmp(reference,"exp")==0) {
        derivatives[0]=exp(x);derivatives[1]=exp(x);derivatives[2]=exp(x);
    } else if (strcmp(reference,"sin")==0) {
        derivatives[0]=sin(x);derivatives[1]=cos(x);derivatives[2]=-sin(x);
    } else if (strcmp(reference,"reciprocal")==0) {
        if (fabs(x)<1e-12) return VMAR_EQUDIF_SINGULAR_COEFFICIENT;
        derivatives[0]=1/x;derivatives[1]=-1/(x*x);derivatives[2]=2/(x*x*x);
    } else return VMAR_EQUDIF_REFERENCE_MISMATCH;
    for (int i=0;i<3;i++) if (!isfinite(derivatives[i]))
        return VMAR_EQUDIF_NONFINITE_VALUE;
    return VMAR_EQUDIF_OK;
}

vmar_equdif_status eq_editable_reference_check(const vmar_equdif_problem *p,
                                                const char *reference) {
    if (!reference || !*reference) return VMAR_EQUDIF_OK;
    double init[3];
    vmar_equdif_status st=registered_reference(reference,p->x0,init);
    if (st!=VMAR_EQUDIF_OK) return st;
    if (fabs(init[0]-p->initial[0])>1e-8 ||
        fabs(init[1]-p->initial[1])>1e-8) return VMAR_EQUDIF_REFERENCE_MISMATCH;
    for (int i=0;i<=100;i++) {
        double x=p->x0+(p->x1-p->x0)*((double)i/100);
        double co[4],d[3];
        st=editable_coefficients(p,x,co);
        if (st!=VMAR_EQUDIF_OK) return st;
        st=registered_reference(reference,x,d);
        if (st!=VMAR_EQUDIF_OK) return st;
        double lhs=co[0]*d[2]+co[1]*d[1]+co[2]*d[0]-co[3];
        if (!isfinite(lhs) || fabs(lhs)>1e-8)
            return VMAR_EQUDIF_REFERENCE_MISMATCH;
    }
    return VMAR_EQUDIF_OK;
}

vmar_equdif_status vmar_equdif_problem_editable(
    const char *a,const char *b,const char *c,const char *g,
    double x0,double y0,double dy0,double x1,const char *reference,
    vmar_equdif_problem **out) {
    if (!a || !b || !c || !g || !out || !isfinite(x0) || !isfinite(x1) ||
        !isfinite(y0) || !isfinite(dy0)) return VMAR_EQUDIF_INVALID_INPUT;
    if (!(x1>x0)) return VMAR_EQUDIF_OUT_OF_DOMAIN;
    vmar_equdif_problem candidate={0};
    candidate.family=EQ_EDITABLE;candidate.dimension=2;
    candidate.x0=x0;candidate.x1=x1;
    candidate.initial[0]=y0;candidate.initial[1]=dy0;
    const char *exprs[4]={a,b,c,g};
    for (int j=0;j<4;j++) {
        vmar_equdif_status st=eq_expression_parse(exprs[j],false,&candidate.functions[j]);
        if (st!=VMAR_EQUDIF_OK) return st;
    }
    for (int i=0;i<=100;i++) {
        double x=x0+(x1-x0)*((double)i/100);
        double coeff[4];
        vmar_equdif_status st=editable_coefficients(&candidate,x,coeff);
        if (st!=VMAR_EQUDIF_OK) return st;
    }
    vmar_equdif_status st=eq_editable_reference_check(&candidate,reference);
    if (st!=VMAR_EQUDIF_OK) return st;
    return install_problem(&candidate,out);
}

vmar_equdif_status eq_problem_field(const vmar_equdif_problem *p,double x,
                                    const double *u,double *rate) {
    if (!p || !u || !rate || !isfinite(x)) return VMAR_EQUDIF_INVALID_INPUT;
    for (uint32_t j=0;j<p->dimension;j++)
        if (!isfinite(u[j])) return VMAR_EQUDIF_NONFINITE_VALUE;
    if (p->family==EQ_EULER) {
        return eq_expression_eval(&p->euler_rhs,x,u[0],&rate[0]);
    }
    if (p->family==EQ_ORDER_N) {
        for (uint32_t j=0;j+1<p->dimension;j++) rate[j]=u[j+1];
        double v=p->forcing;
        for (uint32_t j=0;j<p->dimension;j++) v-=p->coefficients[j]*u[j];
        rate[p->dimension-1]=v;
    } else if (p->family==EQ_EDITABLE) {
        if (x<p->x0-1e-12 || x>p->x1+1e-12) return VMAR_EQUDIF_OUT_OF_DOMAIN;
        double co[4];
        vmar_equdif_status st=editable_coefficients(p,x,co);
        if (st!=VMAR_EQUDIF_OK) return st;
        rate[0]=u[1];
        rate[1]=(co[3]-co[1]*u[1]-co[2]*u[0])/co[0];
    } else return VMAR_EQUDIF_UNSUPPORTED_FAMILY;
    for (uint32_t j=0;j<p->dimension;j++)
        if (!isfinite(rate[j])) return VMAR_EQUDIF_NONFINITE_VALUE;
    return VMAR_EQUDIF_OK;
}
