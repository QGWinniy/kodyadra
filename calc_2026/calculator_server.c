#include "calculator.h"

struct CALCULATOR *
calculator_proc_1_svc(struct CALCULATOR *argp, struct svc_req *rqstp)
{
    static _Thread_local struct CALCULATOR result;
    (void)rqstp;
    result = *argp;

    switch (argp->op) {
    case ADD:
        result.result = argp->arg1 + argp->arg2;
        break;
    case SUB:
        result.result = argp->arg1 - argp->arg2;
        break;
    case MUL:
        result.result = argp->arg1 * argp->arg2;
        break;
    case DIV:
        result.result = argp->arg1 / argp->arg2;
        break;
    default:
        return NULL;
    }
    return &result;
}
