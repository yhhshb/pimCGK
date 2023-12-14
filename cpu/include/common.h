#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include "../../common_types.h"

typedef void (*func_t)(void*, long, int);

int io_init(opt_t const * const opts, io_t *const io_vector, size_t* max_bucket_size);
int io_destroy(io_t* io_vector);
int aggregate_results(opt_t const * const opts, io_t const * const results, len_t *const distances);
int print_aggregated_results(FILE *const ostrm, len_t n, len_t bucket_size, len_t *const distances);

void print_help();
int parse_options(int argc, char **argv, opt_t* opts);
void print_options(FILE* ostrm, opt_t* options);
void print_options_csv(FILE* ostrm, opt_t* options);

#endif
