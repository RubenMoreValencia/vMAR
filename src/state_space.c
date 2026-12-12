#include "internal.h"
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static bool all_finite(const double *x,size_t n) {
    for (size_t i=0;i<n;i++) if (!isfinite(x[i])) return false;
    return true;
}

void eq_state_space_free(eq_state_space *s) {
    if (!s) return;
    free(s->a);free(s->b);free(s->c);free(s->d);free(s->initial);free(s);
}

static double *copy_values(const double *src,size_t n) {
    if (!src || !n || n>SIZE_MAX/sizeof(double)) return NULL;
    double *dst=malloc(n*sizeof(double));
    if (dst) memcpy(dst,src,n*sizeof(double));
    return dst;
}

vmar_equdif_status vmar_equdif_problem_state_space(
    uint32_t nx,uint32_t nu,uint32_t ny,
    const double *a,const double *b,const double *c,const double *d,
    double t0,const double *initial,double t1,vmar_equdif_problem **out) {
    if (!out || *out || !a || !b || !c || !d || !initial ||
        !isfinite(t0) || !isfinite(t1)) return VMAR_EQUDIF_INVALID_INPUT;
    if (!nx || !nu || !ny || nx>VMAR_EQUDIF_MAX_STATE_DIMENSION ||
        nu>VMAR_EQUDIF_MAX_INPUT_DIMENSION || ny>VMAR_EQUDIF_MAX_OUTPUT_DIMENSION)
        return VMAR_EQUDIF_LIMIT_EXCEEDED;
    if (!(t1>t0)) return VMAR_EQUDIF_OUT_OF_DOMAIN;
    size_t nxx=(size_t)nx*nx,nxu=(size_t)nx*nu;
    size_t ynx=(size_t)ny*nx,ynu=(size_t)ny*nu;
    if (!all_finite(a,nxx)||!all_finite(b,nxu)||!all_finite(c,ynx)||
        !all_finite(d,ynu)||!all_finite(initial,nx))
        return VMAR_EQUDIF_NONFINITE_VALUE;
    vmar_equdif_problem *p=calloc(1,sizeof(*p));
    eq_state_space *s=calloc(1,sizeof(*s));
    if (!p || !s) { free(p);free(s);return VMAR_EQUDIF_ALLOCATION_ERROR; }
    s->nx=nx;s->nu=nu;s->ny=ny;
    s->a=copy_values(a,nxx);s->b=copy_values(b,nxu);
    s->c=copy_values(c,ynx);s->d=copy_values(d,ynu);
    s->initial=copy_values(initial,nx);
    if (!s->a||!s->b||!s->c||!s->d||!s->initial) {
        eq_state_space_free(s);free(p);return VMAR_EQUDIF_ALLOCATION_ERROR;
    }
    p->family=EQ_STATE_SPACE;p->dimension=nx;p->x0=t0;p->x1=t1;
    p->state_space=s;*out=p;
    return VMAR_EQUDIF_OK;
}

static vmar_equdif_status validate_eval(const vmar_equdif_problem *p,double t,
                                        const double *x,const double *u) {
    if (!p || p->family!=EQ_STATE_SPACE || !p->state_space || !x || !u || !isfinite(t))
        return VMAR_EQUDIF_INVALID_INPUT;
    if (t<p->x0 || t>p->x1) return VMAR_EQUDIF_OUT_OF_DOMAIN;
    const eq_state_space *s=p->state_space;
    if (!all_finite(x,s->nx) || !all_finite(u,s->nu)) return VMAR_EQUDIF_NONFINITE_VALUE;
    return VMAR_EQUDIF_OK;
}

vmar_equdif_status eq_state_space_field_input(
    const vmar_equdif_problem *p,const double *x,const double *u,double *dx) {
    if (!p || p->family!=EQ_STATE_SPACE || !p->state_space || !x || !u || !dx)
        return VMAR_EQUDIF_INVALID_INPUT;
    const eq_state_space *s=p->state_space;
    double tmp[VMAR_EQUDIF_MAX_STATE_DIMENSION];
    for (uint32_t i=0;i<s->nx;i++) {
        double value=0;
        for (uint32_t j=0;j<s->nx;j++) value+=s->a[(size_t)i*s->nx+j]*x[j];
        for (uint32_t j=0;j<s->nu;j++) value+=s->b[(size_t)i*s->nu+j]*u[j];
        if (!isfinite(value)) return VMAR_EQUDIF_NONFINITE_VALUE;
        tmp[i]=value;
    }
    memcpy(dx,tmp,(size_t)s->nx*sizeof(double));
    return VMAR_EQUDIF_OK;
}

vmar_equdif_status vmar_equdif_state_space_field(
    const vmar_equdif_problem *p,double t,const double *x,const double *u,
    double *dx,uint32_t cap) {
    vmar_equdif_status st=validate_eval(p,t,x,u);
    if (st!=VMAR_EQUDIF_OK) return st;
    if (!dx || cap<p->state_space->nx) return VMAR_EQUDIF_INVALID_INPUT;
    return eq_state_space_field_input(p,x,u,dx);
}

vmar_equdif_status vmar_equdif_state_space_output(
    const vmar_equdif_problem *p,double t,const double *x,const double *u,
    double *y,uint32_t cap) {
    vmar_equdif_status st=validate_eval(p,t,x,u);
    if (st!=VMAR_EQUDIF_OK) return st;
    const eq_state_space *s=p->state_space;
    if (!y || cap<s->ny) return VMAR_EQUDIF_INVALID_INPUT;
    double tmp[VMAR_EQUDIF_MAX_OUTPUT_DIMENSION];
    for (uint32_t i=0;i<s->ny;i++) {
        double value=0;
        for (uint32_t j=0;j<s->nx;j++) value+=s->c[(size_t)i*s->nx+j]*x[j];
        for (uint32_t j=0;j<s->nu;j++) value+=s->d[(size_t)i*s->nu+j]*u[j];
        if (!isfinite(value)) return VMAR_EQUDIF_NONFINITE_VALUE;
        tmp[i]=value;
    }
    memcpy(y,tmp,(size_t)s->ny*sizeof(double));
    return VMAR_EQUDIF_OK;
}
