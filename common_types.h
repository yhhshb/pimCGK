#ifndef GLOBAL_COMMON_H
#define GLOBAL_COMMON_H

#include <inttypes.h>
#include "string_types.h"

/*Simulator*/
#define BUCKET_CAPACITY (6 << 20) // multiples of 8
#define BUCKET_SIZES_CAPACITY (2 << 20)
#define RESULT_CAPACITY BUCKET_SIZES_CAPACITY

/*Actual Hardware*/
// #define BUCKET_CAPACITY (32 << 20) // multiples of 8
// #define BUCKET_SIZES_CAPACITY (8 << 20)
// #define RESULT_CAPACITY BUCKET_SIZES_CAPACITY

typedef struct {
    len_t n; /* number of random sequences (originals) */
    len_t sequence_length; /* length of each random sequence */
    len_t bucket_size; /* number of mutations to be tested */
    len_t embedding_trials; /* number of embeddings to be computed for each pair of (original, mutated) */
    len_t nthreads;
    len_t ndpus;
    char* dpu_binary;
    uint64_t seed;
    double mutation_probability;
    double indel_fraction;
    double extension_probability;
    unsigned char verbose;
    unsigned char check;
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

typedef struct {
    len_t size;
    len_t trials;
} metadata_t;

#endif
