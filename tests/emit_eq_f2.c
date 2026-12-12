/* EQ-F2 deterministic C23 emitter. No R code or R-generated states are read. */
#include "vmar_equdif/equdif.h"
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    COL_ID=0, COL_ROUTE=2, COL_METHOD=3, COL_EQUATION=4,
    COL_A=5, COL_B=6, COL_C=7, COL_G=8, COL_ICS=9,
    COL_X0=10, COL_Y0=11, COL_DY0=12, COL_X1=13,
    COL_STEPS=14, COL_REFERENCE=15, COL_STAGE=17, COL_STATUS=18,
    BANK_FIELDS=20
};

static int split_bank_row(char *line,char *fields[BANK_FIELDS]) {
    int count=0;
    char *cursor=line;
    fields[count++]=cursor;
    for (;*cursor;cursor++) {
        if (*cursor=='\n' || *cursor=='\r') { *cursor='\0';break; }
        if (*cursor==',') {
            *cursor='\0';
            if (count>=BANK_FIELDS) return -1;
            fields[count++]=cursor+1;
        }
    }
    return count==BANK_FIELDS ? 0 : -1;
}

static int require_double(const char *text,double *value) {
    if (!text || !*text) return -1;
    char *end=NULL;
    errno=0;
    *value=strtod(text,&end);
    return errno==0 && end!=text && *end=='\0' && isfinite(*value) ? 0:-1;
}

static int require_steps(const char *text,uint64_t *steps) {
    if (!text || !*text || *text=='-') return -1;
    char *end=NULL;
    errno=0;
    unsigned long long parsed=strtoull(text,&end,10);
    if (errno || end==text || *end) return -1;
    *steps=(uint64_t)parsed;
    return 0;
}

static const char *failure_stage(const char *route,vmar_equdif_status st) {
    if (strcmp(route,"order_n")==0 || strcmp(route,"editable")==0) {
        if (st==VMAR_EQUDIF_GRAMMAR_ERROR ||
            st==VMAR_EQUDIF_UNSUPPORTED_FAMILY || st==VMAR_EQUDIF_LIMIT_EXCEEDED)
            return "parse";
    }
    return "ir";
}

static int emit_one(char *row[BANK_FIELDS],FILE *states,FILE *summaries) {
    const char *id=row[COL_ID],*route=row[COL_ROUTE];
    if (!*id) return -1;
    double x0=0,y0=0,dy0=0,x1=0;
    uint64_t steps=0;
    if (require_double(row[COL_X0],&x0) ||
        require_double(row[COL_X1],&x1) ||
        require_steps(row[COL_STEPS],&steps)) return -1;
    vmar_equdif_problem *p=NULL;
    vmar_equdif_trajectory *tr=NULL;
    vmar_equdif_status st=VMAR_EQUDIF_INVALID_INPUT;
    const char *stage="ir";
    vmar_equdif_method method=VMAR_EQUDIF_RK4_CLASSICAL;
    if (strcmp(route,"euler")==0) {
        if (require_double(row[COL_Y0],&y0)) return -1;
        method=VMAR_EQUDIF_EULER_EXPLICIT;
        st=vmar_equdif_problem_euler(row[COL_EQUATION],x0,y0,x1,&p);
    } else if (strcmp(route,"order_n")==0) {
        st=vmar_equdif_problem_order_n(row[COL_EQUATION],row[COL_ICS],x1,&p);
    } else if (strcmp(route,"editable")==0) {
        if (require_double(row[COL_Y0],&y0) ||
            require_double(row[COL_DY0],&dy0)) return -1;
        st=vmar_equdif_problem_editable(row[COL_A],row[COL_B],row[COL_C],row[COL_G],
            x0,y0,dy0,x1,*row[COL_REFERENCE] ? row[COL_REFERENCE] : NULL,&p);
    } else return -1;
    if (strcmp(row[COL_METHOD],method==VMAR_EQUDIF_EULER_EXPLICIT ?
        "EULER_EXPLICIT":"RK4_CLASSICAL")!=0) return -1;
    if (st==VMAR_EQUDIF_OK) {
        stage="integrate";
        st=vmar_equdif_integrate(p,method,steps,&tr);
    } else stage=failure_stage(route,st);
    const char *observed=st==VMAR_EQUDIF_OK ? "accepted":"rejected";
    if (strcmp(row[COL_STATUS],observed)!=0 ||
        strcmp(row[COL_STAGE],stage)!=0) {
        fprintf(stderr,"%s: expected %s at %s; got %s at %s (%s)\n",
            id,row[COL_STATUS],row[COL_STAGE],observed,stage,
            vmar_equdif_status_message(st));
        vmar_equdif_problem_free(p);
        vmar_equdif_trajectory_free(tr);
        return -1;
    }
    if (tr) {
        fprintf(summaries,"%s,%s,%s,%llu,%llu,%s\n",id,observed,stage,
            (unsigned long long)vmar_equdif_trajectory_field_calls_integration(tr),
            (unsigned long long)vmar_equdif_trajectory_field_calls_reporting(tr),
            vmar_equdif_status_message(st));
        uint32_t dim=vmar_equdif_trajectory_dimension(tr);
        for (uint32_t j=0;j<dim;j++) {
            for (uint64_t k=0;k<=steps;k++) {
                double x=0,u[12]={0};
                if (vmar_equdif_trajectory_state(tr,k,&x,u,12)!=VMAR_EQUDIF_OK)
                    return -1;
                fprintf(states,"%s,%s,%llu,u%u,%.17g,%.17g\n",id,row[COL_METHOD],
                    (unsigned long long)k,j+1,x,u[j]);
            }
        }
    } else {
        fprintf(summaries,"%s,%s,%s,,,%s\n",id,observed,stage,
            vmar_equdif_status_message(st));
    }
    vmar_equdif_problem_free(p);
    vmar_equdif_trajectory_free(tr);
    return 0;
}

int main(int argc,char **argv) {
    if (argc!=4) {
        fprintf(stderr,"usage: emit_eq_f2 BANK_CSV STATES_CSV CASES_CSV\n");
        return 2;
    }
    FILE *bank=fopen(argv[1],"r"),*states=NULL,*summary=NULL;
    if (!bank) { perror(argv[1]);return 1; }
    states=fopen(argv[2],"w");
    if (!states) {perror(argv[2]);fclose(bank);return 1;}
    summary=fopen(argv[3],"w");
    if (!summary) {perror(argv[3]);fclose(bank);fclose(states);return 1;}
    fprintf(states,"case_id,method,step_index,state_name,x,value\n");
    fprintf(summary,"case_id,observed,observed_stage,field_evaluations_integration,field_evaluations_reporting,native_status\n");
    char line[8192];
    if (!fgets(line,sizeof line,bank)) {
        fprintf(stderr,"empty bank\n");fclose(bank);fclose(states);fclose(summary);return 1;
    }
    int records=0,failed=0;
    while (fgets(line,sizeof line,bank)) {
        if (line[0]=='\n' || line[0]=='\r') continue;
        char *fields[BANK_FIELDS];
        if (split_bank_row(line,fields)!=0 || emit_one(fields,states,summary)!=0) {
            fprintf(stderr,"EQ-F2 emitter failed near bank row %d\n",records+2);
            failed=1;
            break;
        }
        ++records;
    }
    fclose(bank);
    if (fclose(states)!=0 || fclose(summary)!=0) failed=1;
    if (records!=18) {fprintf(stderr,"EQ-F2 expected 18 cases, got %d\n",records);failed=1;}
    if (failed) return 1;
    printf("EQ-F2 C23 deterministic emit PASS, cases=%d\n",records);
    return 0;
}
