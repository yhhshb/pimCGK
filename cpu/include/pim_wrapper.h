#ifndef PIM_WRAPPER_H
#define PIM_WRAPPER_H

#include "../include/common.h"

int benchmark_pim(func_t builder, io_wrapper_t* wrap, len_t* index, clock_t* time);
void cgk_pim_exe(void* blob, long idx, int tid);

#endif
