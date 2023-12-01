#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include "string_utils.h"
#include "../../common.h"

typedef void (*func_t)(void*, long, int);

typedef struct {
    len_t n; /* number of random sequences (originals) */
    len_t sequence_length; /* length of each random sequence */
    len_t bucket_size; /* number of mutations to be tested */
    len_t embedding_trials; /* number of embeddings to be computed for each pair of (original, mutated) */
    len_t nthreads;
    len_t ndpus;
    uint64_t seed;
    double mutation_probability;
    double indel_fraction;
    double extension_probability;
    unsigned char verbose;
} opt_t;

typedef struct {
    string_t sequences; /* single concatenation of all sequences in bucket */
    len_t* sizes; /* (compressed) vector of string sizes */
} bucket_t;

typedef struct {
    int err;
    bucket_t bucket;
    len_t* permutation;
} io_slice_t;

typedef struct {
    io_slice_t* slice;
    len_t size;
} io_t;

typedef struct {
    opt_t options;
    io_t v;
} io_wrapper_t;

int io_init(opt_t const * const opts, io_t *const io_vector);
int io_destroy(io_t* io_vector);
int aggregate_results(opt_t const * const opts, io_t const * const results, len_t *const distances);
int print_aggregated_results(FILE *const ostrm, len_t n, len_t bucket_size, len_t *const distances);

void print_help();
int parse_options(int argc, char **argv, opt_t* opts);
void print_options(FILE* ostrm, opt_t* options);

#endif
