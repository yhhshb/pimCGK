#ifndef CPU_WRAPPER_H
#define CPU_WRAPPER_H

#include "common.h"

void ed_cpu_exe(void* blob, long idx, int tid);
void cgk_cpu_exe(void* blob, long idx, int tid);
int benchmark_cpu(func_t builder, io_wrapper_t* wrap, len_t* index, clock_t* time);

#endif
