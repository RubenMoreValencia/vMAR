#include "vmar_equdif/equdif.h"
/* Contract checks must remain active even under CMake Release (-DNDEBUG). */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <math.h>
#include <stdio.h>

static void run_case(vmar_equdif_problem *p, vmar_equdif_method method,
                     uint64_t steps, double target, double tolerance,
                     uint64_t integration, uint64_t reporting) {
    assert(p);
    vmar_equdif_trajectory *tr=NULL;
    assert(vmar_equdif_integrate(p,method,steps,&tr)==VMAR_EQUDIF_OK);
    assert(tr && vmar_equdif_trajectory_steps(tr)==steps);
    assert(vmar_equdif_trajectory_dimension(tr)==vmar_equdif_problem_dimension(p));
    assert(vmar_equdif_trajectory_field_calls_integration(tr)==integration);
    assert(vmar_equdif_trajectory_field_calls_reporting(tr)==reporting);
    double initial[12]={0},value[12]={0},x=-1;
    uint32_t n=vmar_equdif_problem_dimension(p);
    assert(vmar_equdif_problem_initial(p,initial,12)==VMAR_EQUDIF_OK);
    assert(vmar_equdif_trajectory_state(tr,0,&x,value,12)==VMAR_EQUDIF_OK);
    assert(fabs(x-vmar_equdif_problem_x0(p))<1e-14);
    for (uint32_t i=0;i<n;i++) assert(initial[i]==value[i]);
    assert(vmar_equdif_trajectory_state(tr,steps,&x,value,12)==VMAR_EQUDIF_OK);
    assert(fabs(x-vmar_equdif_problem_x1(p))<1e-13);
    assert(fabs(value[0]-target)<tolerance);
    assert(vmar_equdif_trajectory_state(tr,steps+1,&x,value,12)==VMAR_EQUDIF_INVALID_INPUT);
    vmar_equdif_trajectory_free(tr);
    vmar_equdif_problem_free(p);
}

int main(void) {
    vmar_equdif_problem *p=NULL;
    assert(vmar_equdif_api_version()==(0U<<16|5U));
    assert(vmar_equdif_problem_euler("y'=xy",0,2,0.4,&p)==VMAR_EQUDIF_OK);
    run_case(p,VMAR_EQUDIF_EULER_EXPLICIT,8,2*exp(.4*.4/2),.03,8,0);
    assert(vmar_equdif_problem_euler("y'=y^2",0,1,.2,&p)==VMAR_EQUDIF_OK);
    run_case(p,VMAR_EQUDIF_EULER_EXPLICIT,4,1.25,.02,4,0);
    assert(vmar_equdif_problem_order_n("y'''+3*y''+3*y'+y=0",
        "y(0)=1;y'(0)=-1;y''(0)=1",2,&p)==VMAR_EQUDIF_OK);
    run_case(p,VMAR_EQUDIF_RK4_CLASSICAL,80,exp(-2),2e-8,320,81);
    assert(vmar_equdif_problem_order_n("y^(4)+2*y''+y=0",
        "y(0)=0;y'(0)=1;y''(0)=0;y'''(0)=-1",2,&p)==VMAR_EQUDIF_OK);
    run_case(p,VMAR_EQUDIF_RK4_CLASSICAL,80,sin(2),1e-7,320,81);
    assert(vmar_equdif_problem_order_n("y^(4)+2*y''+y=0",
        "y(0)=0;y'(0)=0;y''(0)=2;y'''(0)=0",8,&p)==VMAR_EQUDIF_OK);
    run_case(p,VMAR_EQUDIF_RK4_CLASSICAL,160,8*sin(8),1e-4,640,161);
    assert(vmar_equdif_problem_editable("1+x^2","x","1","(x^2+x+2)*exp(x)",
        0,1,1,2,"exp",&p)==VMAR_EQUDIF_OK);
    run_case(p,VMAR_EQUDIF_RK4_CLASSICAL,200,exp(2),1e-7,800,0);
    assert(vmar_equdif_problem_editable("1","2/x","0","0",
        1,1,-1,2,"reciprocal",&p)==VMAR_EQUDIF_OK);
    run_case(p,VMAR_EQUDIF_RK4_CLASSICAL,200,.5,1e-7,800,0);
    assert(vmar_equdif_problem_editable("1","x","x^2","(x^2-1)*sin(x)+x*cos(x)",
        0,0,1,2,"sin",&p)==VMAR_EQUDIF_OK);
    run_case(p,VMAR_EQUDIF_RK4_CLASSICAL,200,sin(2),1e-7,800,0);
    assert(vmar_equdif_problem_editable("1+x^2","x","1","cos(x)",
        0,1,0,1,NULL,&p)==VMAR_EQUDIF_OK);
    run_case(p,VMAR_EQUDIF_RK4_CLASSICAL,40,1.0,1.0,160,0);
    assert(vmar_equdif_problem_order_n("y^(13)+y=0","y(0)=1;y'(0)=1",2,&p)!=VMAR_EQUDIF_OK);
    assert(vmar_equdif_problem_order_n("y''+y=0","y(0)=1",2,&p)==VMAR_EQUDIF_INVALID_INPUT);
    assert(vmar_equdif_problem_editable("system('echo unsafe')","0","0","0",
        0,0,0,2,NULL,&p)==VMAR_EQUDIF_GRAMMAR_ERROR);
    assert(vmar_equdif_problem_editable("sqrt(x)","0","0","0",
        0,0,0,2,NULL,&p)==VMAR_EQUDIF_GRAMMAR_ERROR);
    assert(vmar_equdif_problem_editable("1","x^10","0","0",
        0,0,0,2,NULL,&p)==VMAR_EQUDIF_GRAMMAR_ERROR);
    assert(vmar_equdif_problem_editable("1","2/x","0","0",
        0,1,-1,2,NULL,&p)==VMAR_EQUDIF_SINGULAR_COEFFICIENT);
    assert(vmar_equdif_problem_editable("0","0","0","0",
        0,0,0,2,NULL,&p)==VMAR_EQUDIF_SINGULAR_COEFFICIENT);
    assert(vmar_equdif_problem_editable("1","0","1","0",
        0,0,1,2,"exp",&p)==VMAR_EQUDIF_REFERENCE_MISMATCH);
    puts("test_equdif PASS");
    return 0;
}
