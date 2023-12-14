
#include <stdlib.h>
#include <stdio.h>
#include <assert.h>
#include "../include/common.h"
#include "../include/exceptions.h"
#include "../include/mutate.h"
#include "../include/string_utils.h"
#include "../../bundled/klib/include/ketopt.h"

#define TRUE 1
#define FALSE 0

int bucket_init(opt_t const* const opts, xoshiro256pp_state_t *const state, bucket_t* bucket) {
    string_t buffer;
    len_t i;
    int err;

    assert(opts);
    assert(state);
    assert(bucket);

    err = OK;
    if (!err) err = string_create(&buffer, opts->sequence_length);
    if (!err) err = string_create(&bucket->sequences, 0);//opts->sequence_length * opts->bucket_size);
    if (!err) err = string_reserve(&bucket->sequences, BUCKET_CAPACITY);
    if (!err) err = get_random_string(state, &bucket->sequences, opts->sequence_length);
    // fprintf(stderr, "original:\n%.*s\n", opts->sequence_length, bucket->sequences.payload);
    bucket->sizes = (len_t*)malloc(opts->bucket_size * sizeof(len_t));
    if (bucket->sizes == NULL) err = MALLOC_ERROR;
    bucket->sizes[0] = opts->sequence_length;
    for (i = 1; i < opts->bucket_size && !err; ++i) {
        err = mutate(state, bucket->sequences.payload, bucket->sizes[0], opts->mutation_probability, opts->indel_fraction, opts->extension_probability, &buffer);
        bucket->sizes[i] = buffer.size + bucket->sizes[i-1];
        if (!err) err = string_concat(&bucket->sequences, &buffer);
        // fprintf(stderr, "mutated [%u]:\n%.*s\n", i - 1, buffer.size, buffer.payload);
    }
    if (!err) string_destroy(&buffer);
    return err;
}

int bucket_destroy(bucket_t *const bucket) {
    int err;
    err = OK;
    err = string_destroy(&bucket->sequences);
    if (bucket->sizes) {
        free(bucket->sizes);
        bucket->sizes = NULL;
    }
    return err;
}

int io_init(opt_t const * const opts, io_t *const io_vector, size_t* max_bucket_len) {
    xoshiro256pp_state_t state;
    int i;

    assert(opts);
    assert(io_vector);
    assert(max_bucket_len);

    xoshiro256pp_seed_state(&state, opts->seed);
    io_vector->size = opts->n;
    io_vector->slice = (io_slice_t*)malloc(opts->n * sizeof(io_slice_t));
    if (io_vector->slice == NULL) return MALLOC_ERROR;
    *max_bucket_len = 0;
    for (i = 0; i < io_vector->size; ++i) {
        bucket_init(opts, &state, &io_vector->slice[i].bucket);
        io_vector->slice[i].permutation = (len_t*)malloc((opts->bucket_size - 1) * sizeof(len_t));
        if (io_vector->slice[i].permutation == NULL) return MALLOC_ERROR;
        io_vector->slice[i].err = OK;
        *max_bucket_len = *max_bucket_len < io_vector->slice[i].bucket.sequences.size ? io_vector->slice[i].bucket.sequences.size : *max_bucket_len;
    }
    return OK;
}

int io_destroy(io_t *const io_vector) {
    int i, err;
    err = OK;
    for (i = 0; i < io_vector->size; ++i) {
        err = bucket_destroy(&io_vector->slice[i].bucket);
        if (io_vector->slice[i].permutation) {
            free(io_vector->slice[i].permutation);
            io_vector->slice[i].permutation = NULL;
        }
    }
    free(io_vector->slice);
    io_vector->slice = NULL;
    return err;
}

typedef struct {
    len_t idx;
    len_t val;
} pair_t;

int sort_pair_by_value(const void* a, const void* b) {
    pair_t p1 = *(const pair_t*)a;
    pair_t p2 = *(const pair_t*)b;

    if (p1.val == p2.val) return (long)p1.idx - (long)p2.idx; /* stable sorting */
    return (long)p1.val - (long)p2.val;
}

int aggregate_results(opt_t const * const opts, io_t const * const results, len_t *const index) {
    pair_t* pairs;
    size_t psize;
    int err, i, j;

    assert(opts);
    assert(results);
    assert(index);

    psize = opts->bucket_size - 1;
    pairs = (pair_t*) malloc(psize * sizeof(pair_t));
    for (i = 0; i < results->size; ++i) {
        for (j = 0; j < psize; ++j) {
            assert(results->slice);
            assert(results->slice[i].permutation);
            pairs[j].idx = j;
            pairs[j].val = results->slice[i].permutation[j];
        }

        /*
        fprintf(stderr, "Before sorting:\n");
        for (j = 0; j < psize; ++j) {
            fprintf(stderr, "(%u, %u), ", pairs[j].idx, pairs[j].val);
        }
        fprintf(stderr, "\n");
        */
        
        qsort(pairs, psize, sizeof(pair_t), sort_pair_by_value);

        /*
        fprintf(stderr, "After sorting:\n");
        for (j = 0; j < psize; ++j) {
            fprintf(stderr, "(%u, %u), ", pairs[j].idx, pairs[j].val);
        }
        fprintf(stderr, "\n");
        */

        for (j = 0; j < psize; ++j) {
            // fprintf(stderr, "index[%llu] = %llu\n", i * psize + j, pairs[j].idx);
            index[i * psize + j] = pairs[j].idx;
        }
    }

    free(pairs);
    return OK;
}

int print_aggregated_results(FILE* ostrm, len_t n, len_t bucket_size, len_t* distances) {
    int i, j;
    size_t dlen, psize;

    assert(ostrm);
    assert(distances);

    psize = bucket_size - 1;
    dlen = n * psize;
    
    for (i = 0; i < n; ++i) {
        fprintf(ostrm, "[");
        for (j = 0; j < psize; ++j) {
            fprintf(ostrm, "%u", distances[i * psize + j]);
            if (j != psize - 1) fprintf(ostrm, ", ");
        }
        fprintf(ostrm, "]\n");
    }
    
    return OK;
}

void print_help() {
    fprintf(stderr, "Options:\n");
    fprintf(stderr, "\t-x : path to the DPU executable\n");
    fprintf(stderr, "\t-n : number of strings [0]\n");
    fprintf(stderr, "\t-l : length of the strings [maximum allowed number for the given bucket size]\n");
    fprintf(stderr, "\t-b : bucket size (random sequence + its mutations) [%lu]\n", BUCKET_SIZES_CAPACITY / sizeof(len_t));
    fprintf(stderr, "\t-d : embedding trials for the same pair of sequences [0]\n");
    fprintf(stderr, "\t-t : number of threads [1]\n");
    fprintf(stderr, "\t-u : number of DPUs [1]\n");
    fprintf(stderr, "\t-s : seed [42]\n");
    fprintf(stderr, "\t-m : overall mutation probability for each trial [0] (0 <= m <= 1)\n");
    fprintf(stderr, "\t-f : indel fraction of the total mutations [0] (0 <= f <= 1)\n");
    fprintf(stderr, "\t-e : extension probability of each indel [0] (0 <= e <= 1)\n");
    fprintf(stderr, "\t-v : verbosity level [0]\n");
    fprintf(stderr, "\t-c : compare CPU and DPU outputs for consistency check\n");
}

int parse_options(int argc, char **argv, opt_t* opts) {
    ketopt_t kopt;
    int i, c;

    assert(opts);

    kopt = KETOPT_INIT;
    opts->n = 0;
    opts->sequence_length = 0;
    opts->bucket_size = BUCKET_SIZES_CAPACITY / sizeof(len_t);
    opts->embedding_trials = 0;
    opts->nthreads = 1;
    opts->ndpus = 1;
    opts->dpu_binary = NULL;
    opts->seed = 42;
    opts->mutation_probability = 0;
    opts->indel_fraction = 0;
    opts->extension_probability = 0;
    opts->verbose = 0;
    opts->check = 0;

    while((c = ketopt(&kopt, argc, argv, 1, "l:n:b:d:t:u:x:s:m:f:e:v:ch", NULL)) >= 0) {
        /**/ if (c == 'n') opts->n = strtoul(kopt.arg, NULL, 10);
        else if (c == 'l') opts->sequence_length = strtoul(kopt.arg, NULL, 10);
        else if (c == 'b') opts->bucket_size = strtoul(kopt.arg, NULL, 10);
        else if (c == 'd') opts->embedding_trials = strtoul(kopt.arg, NULL, 10);
        else if (c == 't') opts->nthreads = strtoul(kopt.arg, NULL, 10);
        else if (c == 'u') opts->ndpus = strtoul(kopt.arg, NULL, 10);
        else if (c == 'x') opts->dpu_binary = kopt.arg;
        else if (c == 's') opts->seed = strtoul(kopt.arg, NULL, 10);
        else if (c == 'm') opts->mutation_probability = strtod(kopt.arg, NULL);
        else if (c == 'f') opts->indel_fraction = strtod(kopt.arg, NULL);
        else if (c == 'e') opts->extension_probability = strtod(kopt.arg, NULL);
        else if (c == 'v') {
            size_t verbose = strtoul(kopt.arg, NULL, 10);
            if (verbose > 255) {
                fprintf(stderr, "too high degree of verbosiness\n");
                return ERROR;
            }
            opts->verbose = (unsigned char)verbose;
        } else if (c == 'c') {
            opts->check = TRUE;
        } else if (c == 'h') {
            print_help();
            return OK;
        } else if (c == '?') {
            fprintf(stderr, "unknown opt: -%c\n", kopt.opt ? kopt.opt : ':');
            return ERROR;
        } else if (c == ':') {
            fprintf(stderr, "missing arg: -%c\n", kopt.opt ? kopt.opt : ':');
            return ERROR;
        } else {
            print_help();
            return ERROR;
        }
    }
    if (!opts->dpu_binary) {
        fprintf(stderr, "Missing DPU executable\n");
        return ARGUMENT_ERROR;
    }
    if (opts->bucket_size && opts->sequence_length == 0) {
        opts->sequence_length = BUCKET_CAPACITY / opts->bucket_size;
    }
    if (opts->verbose > 0) fprintf(stderr, "Total comparisons: %lu\n", (size_t)opts->n * opts->bucket_size * opts->embedding_trials);
    return OK;
}

void print_options(FILE* ostrm, opt_t* options) {
    assert(ostrm);
    assert(options);
    fprintf(ostrm, "number of sequences: %u\n", options->n);
    fprintf(ostrm, "sequence length: %u\n", options->sequence_length);
    fprintf(ostrm, "bucket size: %u\n", options->bucket_size);
    fprintf(ostrm, "embedding trials: %u\n", options->embedding_trials);
    fprintf(ostrm, "threads: %u\n", options->nthreads);
    fprintf(ostrm, "DPUs: %u\n", options->ndpus);
    fprintf(ostrm, "mutation probability: %f\n", options->mutation_probability);
    fprintf(ostrm, "indel fraction: %f\n", options->indel_fraction);
    fprintf(ostrm, "extension probability: %f\n", options->extension_probability);
    fprintf(ostrm, "seed: %lu\n", options->seed);
    fprintf(ostrm, "DPU executable: %s\n", options->dpu_binary);
}

void print_options_csv(FILE* ostrm, opt_t* options) {
    assert(ostrm);
    assert(options);
    fprintf(ostrm, "%u,", options->n);
    fprintf(ostrm, "%u,", options->sequence_length);
    fprintf(ostrm, "%u,", options->bucket_size);
    fprintf(ostrm, "%u,", options->embedding_trials);
    fprintf(ostrm, "%u,", options->nthreads);
    fprintf(ostrm, "%u,", options->ndpus);
    fprintf(ostrm, "%f,", options->mutation_probability);
    fprintf(ostrm, "%f,", options->indel_fraction);
    fprintf(ostrm, "%f,", options->extension_probability);
    fprintf(ostrm, "%lu", options->seed);
}
