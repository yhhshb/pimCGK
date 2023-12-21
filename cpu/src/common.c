
#include <stdlib.h>
#include <stdio.h>
#include <assert.h>
#include "../include/common.h"
#include "../include/exceptions.h"
#include "../include/mutate.h"
#include "../include/utils.h"
#include "../../bundled/klib/include/ketopt.h"

#define TRUE 1
#define FALSE 0

int io_init(opt_t const * const opts, io_t *const io_vector, size_t* max_bucket_len) {
    xoshiro256pp_state_t state;
    size_t buffer_size, bucket_start, mutated_start, mutated_length;
    size_t i, j;
    int err;

    assert(opts);
    assert(io_vector);
    assert(max_bucket_len);

    err = OK;
    buffer_size = opts->n * opts->bucket_size * opts->sequence_length;
    if (opts->verbose > 0) fprintf(stderr, "Allocating data...");
    io_vector->buckets_buffer = (char*)malloc(buffer_size);
    if (io_vector->buckets_buffer == NULL) return MALLOC_ERROR;
    io_vector->sizes_buffer = (len_t*)malloc(opts->bucket_size * opts->n * sizeof(len_t) + 8);
    if (io_vector->sizes_buffer == NULL) return MALLOC_ERROR;
    io_vector->permutation_buffer = (uint64_t*)malloc((opts->bucket_size - 1) * opts->n * sizeof(uint64_t));
    if (io_vector->permutation_buffer == NULL) return MALLOC_ERROR;
    io_vector->buckets = (io_bucket_t*)malloc(opts->n * sizeof(io_bucket_t));
    if (io_vector->buckets == NULL) return MALLOC_ERROR;
    if (opts->verbose > 0) {
        fprintf(stderr, "DONE!\n");
        fprintf(stderr, "Generating data...");
    }

    *max_bucket_len = 0;
    bucket_start = 0;
    xoshiro256pp_seed_state(&state, opts->seed);
    for (i = 0; !err && i < opts->n; ++i) {
        io_vector->buckets[i].err = OK;
        mutated_start = 0;
        io_vector->buckets[i].permutation = &io_vector->permutation_buffer[(opts->bucket_size - 1) * i];
        io_vector->buckets[i].sizes = &io_vector->sizes_buffer[i * opts->bucket_size];
        io_vector->buckets_buffer = update_buffer(io_vector->buckets_buffer, &buffer_size, bucket_start + opts->sequence_length);
        if (io_vector->buckets_buffer == NULL) {
            free(io_vector->permutation_buffer);
            free(io_vector->sizes_buffer);
            free(io_vector->buckets);
            return MALLOC_ERROR;
        }
        err = get_random_string(&state, io_vector->buckets_buffer + bucket_start + mutated_start, opts->sequence_length);
        io_vector->buckets[i].sizes[0] = opts->sequence_length;
        mutated_start = opts->sequence_length;
        for (j = 1; !err && j < opts->bucket_size; ++j) {
            err = mutate(
                &state, 
                &io_vector->buckets_buffer, 
                &buffer_size, 
                io_vector->buckets[i].sizes[0], 
                opts->mutation_probability, 
                opts->indel_fraction, 
                opts->extension_probability,
                bucket_start + mutated_start,
                &mutated_length
            );
            io_vector->buckets[i].sizes[j] = io_vector->buckets[i].sizes[j-1] + mutated_length;
            mutated_start += mutated_length;
        }
        if (*max_bucket_len < mutated_start) *max_bucket_len = mutated_start;
        bucket_start += mutated_start;
    }
    /*Now that the buffer won't be reallocated (probably), save buckets starting positions*/
    bucket_start = 0;
    for (i = 0; !err && i < opts->n; ++i) {
        io_vector->buckets[i].sequences = &io_vector->buckets_buffer[bucket_start];
        if (opts->bucket_size) bucket_start += io_vector->buckets[i].sizes[opts->bucket_size - 1];
    }
    /*If the buffer is not big enough to avoid overflows during transfers to DPUs, reallocate one last time*/
    if (((io_vector->buckets[0].sequences + buffer_size) - io_vector->buckets[opts->n - 1].sequences - 8) < *max_bucket_len) {
        io_vector->buckets_buffer = update_buffer(
            io_vector->buckets_buffer, 
            &buffer_size, 
            roundup((io_vector->buckets[opts->n - 1].sequences - io_vector->buckets[0].sequences) + *max_bucket_len, 8)
        );
        bucket_start = 0; /*...aaaand we need to update the starting positions, since the pointers are now invalidated*/
        for (i = 0; !err && i < opts->n; ++i) {
            io_vector->buckets[i].sequences = &io_vector->buckets_buffer[bucket_start];
            if (opts->bucket_size) bucket_start += io_vector->buckets[i].sizes[opts->bucket_size - 1];
        }
    }
    if (opts->verbose > 0) fprintf(stderr, "DONE!\n");
    return err;
}

int io_destroy(io_t *const io_vector) {
    int err;
    assert(io_vector);
    err = OK;
    // for (i = 0; i < io_vector->size; ++i) {
    //     err = bucket_destroy(&io_vector->slices[i].bucket);
    //     if (io_vector->slices[i].permutation) {
    //         free(io_vector->slices[i].permutation);
    //         io_vector->slices[i].permutation = NULL;
    //     }
    // }
    free(io_vector->buckets_buffer);
    free(io_vector->sizes_buffer);
    free(io_vector->permutation_buffer);
    free(io_vector->buckets);
    io_vector->buckets_buffer = NULL;
    io_vector->sizes_buffer = NULL;
    io_vector->permutation_buffer = NULL;
    io_vector->buckets = NULL;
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
    size_t psize, i, j;
    int err;

    assert(opts);
    assert(results);
    assert(index);

    psize = opts->bucket_size - 1;
    pairs = (pair_t*) malloc(psize * sizeof(pair_t));
    if (!pairs) return MALLOC_ERROR;
    for (i = 0; i < opts->n; ++i) {
        for (j = 0; j < psize; ++j) {
            assert(results->buckets);
            assert(results->buckets[i].permutation);
            pairs[j].idx = j;
            pairs[j].val = (len_t)results->buckets[i].permutation[j];
        }

        if (opts->verbose > 2) {
            fprintf(stderr, "Before sorting:\n");
            for (j = 0; j < psize; ++j) {
                fprintf(stderr, "(%llu, %llu), ", pairs[j].idx, pairs[j].val);
            }
            fprintf(stderr, "\n");
        }
        
        qsort(pairs, psize, sizeof(pair_t), sort_pair_by_value);

        if (opts->verbose > 2) {
            fprintf(stderr, "After sorting:\n");
            for (j = 0; j < psize; ++j) {
                fprintf(stderr, "(%llu, %llu), ", pairs[j].idx, pairs[j].val);
            }
            fprintf(stderr, "\n");
        }

        for (j = 0; j < psize; ++j) index[i * psize + j] = pairs[j].idx;
    }

    if (pairs) free(pairs);
    return OK;
}

int print_aggregated_results(FILE* ostrm, len_t n, len_t bucket_size, len_t* distances) {
    int i, j, dlen, psize;

    assert(ostrm);
    assert(distances);

    psize = bucket_size - 1;
    dlen = n * psize;
    
    for (i = 0; i < n; ++i) {
        fprintf(ostrm, "[");
        for (j = 0; j < psize; ++j) {
            fprintf(ostrm, "%llu", distances[i * psize + j]);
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
    fprintf(stderr, "\t-b : bucket size (random sequence + its mutations) [%u]\n", BUCKET_SIZES_CAPACITY);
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
    int c;

    assert(opts);

    kopt = KETOPT_INIT;
    opts->n = 0;
    opts->sequence_length = 0;
    opts->bucket_size = BUCKET_SIZES_CAPACITY;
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
    if (opts->bucket_size * opts->sequence_length > BUCKET_CAPACITY) {
        fprintf(stderr, "Sequences won't fit inside buckets for the specified parameters (decrease either -b or -l)\n");
        return ARGUMENT_ERROR;
    }
    if (opts->nthreads > opts->n) opts->nthreads = opts->n;
    if (opts->ndpus > opts->n) opts->ndpus = opts->n;
    if (opts->verbose > 0) fprintf(stderr, "Total comparisons: %llu\n", (size_t)opts->n * opts->bucket_size * opts->embedding_trials);
    return OK;
}

void print_options(FILE* ostrm, opt_t* options) {
    assert(ostrm);
    assert(options);
    fprintf(ostrm, "number of sequences: %llu\n", options->n);
    fprintf(ostrm, "sequence length: %llu\n", options->sequence_length);
    fprintf(ostrm, "bucket size: %llu\n", options->bucket_size);
    fprintf(ostrm, "embedding trials: %llu\n", options->embedding_trials);
    fprintf(ostrm, "threads: %llu\n", options->nthreads);
    fprintf(ostrm, "DPUs: %llu\n", options->ndpus);
    fprintf(ostrm, "mutation probability: %f\n", options->mutation_probability);
    fprintf(ostrm, "indel fraction: %f\n", options->indel_fraction);
    fprintf(ostrm, "extension probability: %f\n", options->extension_probability);
    fprintf(ostrm, "seed: %llu\n", options->seed);
    fprintf(ostrm, "DPU executable: %s\n", options->dpu_binary);
}

void print_options_csv(FILE* ostrm, opt_t* options) {
    assert(ostrm);
    assert(options);
    fprintf(ostrm, "%llu,", options->n);
    fprintf(ostrm, "%llu,", options->sequence_length);
    fprintf(ostrm, "%llu,", options->bucket_size);
    fprintf(ostrm, "%llu,", options->embedding_trials);
    fprintf(ostrm, "%llu,", options->nthreads);
    fprintf(ostrm, "%llu,", options->ndpus);
    fprintf(ostrm, "%f,", options->mutation_probability);
    fprintf(ostrm, "%f,", options->indel_fraction);
    fprintf(ostrm, "%f,", options->extension_probability);
    fprintf(ostrm, "%llu", options->seed);
}

/*
int bucket_init(opt_t const* const opts, xoshiro256pp_state_t *const state, bucket_t* bucket) {
    string_t buffer;
    len_t i;
    int err;

    assert(opts);
    assert(state);
    assert(bucket);

    err = OK;
    if (!err) err = string_create(&buffer, opts->sequence_length);
    if (!err) err = string_create(&bucket->sequences, 0);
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
*/
