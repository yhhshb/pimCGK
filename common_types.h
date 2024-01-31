#ifndef GLOBAL_COMMON_H
#define GLOBAL_COMMON_H

#include <inttypes.h>

#define MRAM_SIZE (64 << 20)
#define BUCKET_SIZES_CAPACITY (1 << 20) // 1MiB of elements of length sizeof(len_t)
#define RESULT_CAPACITY BUCKET_SIZES_CAPACITY
#define BUCKET_CAPACITY (MRAM_SIZE - 8*(BUCKET_SIZES_CAPACITY + RESULT_CAPACITY) - 16) // multiples of 8, 16 is for metadata

typedef uint32_t len_t;
#define LEN_MAX 0xFFFFFFFF
#define ALGOSIZE 3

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
    unsigned char algo_start;
    unsigned char algo_end;
} opt_t;

typedef struct {
    int err;
    char* sequences; /* single concatenation of all sequences in bucket */
    len_t* sizes; /* (compressed) vector of string sizes */
    uint64_t* permutation; /*This cannot be 32 bits because buffers are slices of a bigger array and overlaps might occur if rounding for alignments*/
} io_bucket_t;

typedef struct {
    char* buckets_buffer;
    len_t* sizes_buffer;
    uint64_t* permutation_buffer;
    io_bucket_t* buckets;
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
