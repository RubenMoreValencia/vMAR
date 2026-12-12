#include "internal.h"
#include <math.h>
#include <stdint.h>
#include <stdlib.h>

static vmar_equdif_status field_counted(const vmar_equdif_problem *p,
                                       double x,const double *u,double *rate,
                                       uint64_t *counter) {
    vmar_equdif_status st=eq_problem_field(p,x,u,rate);
    ++*counter;
    return st;
}

vmar_equdif_status vmar_equdif_integrate(const vmar_equdif_problem *p,
                                         vmar_equdif_method method,
                                         uint64_t steps,
                                         vmar_equdif_trajectory **out) {
    if (!p || !out) return VMAR_EQUDIF_INVALID_INPUT;
    if (p->family==EQ_STATE_SPACE) return VMAR_EQUDIF_UNSUPPORTED_FAMILY;
    if (steps==0 || steps>100000) return VMAR_EQUDIF_INVALID_INPUT;
    if (p->family==EQ_EDITABLE && steps<4) return VMAR_EQUDIF_INVALID_INPUT;
    if ((p->family==EQ_EULER && method!=VMAR_EQUDIF_EULER_EXPLICIT) ||
        (p->family!=EQ_EULER && method!=VMAR_EQUDIF_RK4_CLASSICAL))
        return VMAR_EQUDIF_UNSUPPORTED_FAMILY;
    double h=(p->x1-p->x0)/(double)steps;
    if (!isfinite(h) || !(h>0)) return VMAR_EQUDIF_OUT_OF_DOMAIN;
    uint64_t len=steps+1;
    if (len > SIZE_MAX / sizeof(double) ||
        len > SIZE_MAX / (sizeof(double)*p->dimension))
        return VMAR_EQUDIF_LIMIT_EXCEEDED;
    vmar_equdif_trajectory *tr=calloc(1,sizeof(*tr));
    if (!tr) return VMAR_EQUDIF_ALLOCATION_ERROR;
    tr->coordinates=calloc((size_t)len,sizeof(double));
    tr->states=calloc((size_t)len*p->dimension,sizeof(double));
    if (!tr->coordinates || !tr->states) {
        vmar_equdif_trajectory_free(tr);
        return VMAR_EQUDIF_ALLOCATION_ERROR;
    }
    tr->steps=steps;tr->dimension=p->dimension;
    for (uint64_t k=0;k<len;k++)
        tr->coordinates[k]=p->x0+(p->x1-p->x0)*(double)k/(double)steps;
    for (uint32_t j=0;j<p->dimension;j++) tr->states[j]=p->initial[j];
    for (uint64_t k=0;k<steps;k++) {
        const double t=tr->coordinates[k];
        const double *u=&tr->states[k*p->dimension];
        double *v=&tr->states[(k+1)*p->dimension];
        double k1[VMAR_EQUDIF_MAX_ORDER],k2[VMAR_EQUDIF_MAX_ORDER];
        double k3[VMAR_EQUDIF_MAX_ORDER],k4[VMAR_EQUDIF_MAX_ORDER];
        double tmp[VMAR_EQUDIF_MAX_ORDER];
        vmar_equdif_status st=field_counted(p,t,u,k1,&tr->field_integration);
        if (st!=VMAR_EQUDIF_OK) {vmar_equdif_trajectory_free(tr);return st;}
        if (method==VMAR_EQUDIF_EULER_EXPLICIT) {
            v[0]=u[0]+h*k1[0];
        } else {
            for (uint32_t j=0;j<p->dimension;j++) tmp[j]=u[j]+h*k1[j]/2;
            st=field_counted(p,t+h/2,tmp,k2,&tr->field_integration);
            if (st!=VMAR_EQUDIF_OK) {vmar_equdif_trajectory_free(tr);return st;}
            for (uint32_t j=0;j<p->dimension;j++) tmp[j]=u[j]+h*k2[j]/2;
            st=field_counted(p,t+h/2,tmp,k3,&tr->field_integration);
            if (st!=VMAR_EQUDIF_OK) {vmar_equdif_trajectory_free(tr);return st;}
            for (uint32_t j=0;j<p->dimension;j++) tmp[j]=u[j]+h*k3[j];
            st=field_counted(p,tr->coordinates[k+1],tmp,k4,&tr->field_integration);
            if (st!=VMAR_EQUDIF_OK) {vmar_equdif_trajectory_free(tr);return st;}
            for (uint32_t j=0;j<p->dimension;j++)
                v[j]=u[j]+h*(k1[j]+2*k2[j]+2*k3[j]+k4[j])/6;
        }
        for (uint32_t j=0;j<p->dimension;j++) {
            if (!isfinite(v[j])) {
                vmar_equdif_trajectory_free(tr);
                return VMAR_EQUDIF_NONFINITE_VALUE;
            }
        }
    }
    /* R F2.0-B explicitly samples field rates at every finalized state.
     * This cost is separate from its 4N RK4 step calls. */
    if (p->family==EQ_ORDER_N) {
        double rates[VMAR_EQUDIF_MAX_ORDER];
        for (uint64_t k=0;k<len;k++) {
            vmar_equdif_status st=field_counted(p,tr->coordinates[k],
                &tr->states[k*p->dimension],rates,&tr->field_reporting);
            if (st!=VMAR_EQUDIF_OK) {vmar_equdif_trajectory_free(tr);return st;}
        }
    }
    *out=tr;
    return VMAR_EQUDIF_OK;
}

void vmar_equdif_trajectory_free(vmar_equdif_trajectory *tr) {
    if (!tr) return;
    free(tr->coordinates);
    free(tr->states);
    free(tr);
}

uint64_t vmar_equdif_trajectory_steps(const vmar_equdif_trajectory *tr) {
    return tr ? tr->steps : 0;
}
uint32_t vmar_equdif_trajectory_dimension(const vmar_equdif_trajectory *tr) {
    return tr ? tr->dimension : 0;
}
uint64_t vmar_equdif_trajectory_field_calls_integration(const vmar_equdif_trajectory *tr) {
    return tr ? tr->field_integration : 0;
}
uint64_t vmar_equdif_trajectory_field_calls_reporting(const vmar_equdif_trajectory *tr) {
    return tr ? tr->field_reporting : 0;
}
vmar_equdif_status vmar_equdif_trajectory_state(const vmar_equdif_trajectory *tr,
                                                 uint64_t index,double *x,
                                                 double *out,uint32_t capacity) {
    if (!tr || !x || !out || index>tr->steps || capacity<tr->dimension)
        return VMAR_EQUDIF_INVALID_INPUT;
    *x=tr->coordinates[index];
    for (uint32_t j=0;j<tr->dimension;j++)
        out[j]=tr->states[index*tr->dimension+j];
    return VMAR_EQUDIF_OK;
}
