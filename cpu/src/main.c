#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "../../bundled/klib/include/ketopt.h"
#include "../include/string_utils.h"
#include "../include/mutate.h"
#include "../include/edit_distance.h"
#include "../include/tests.h"

typedef struct {
    len_t sequence_length;
    size_t mutation_trials;
    size_t embedding_trials;
    uint64_t seed;
    double mutation_probability;
    double indel_fraction;
    double extension_probability;
} opt_t;

int parse_options(int argc, char **argv, opt_t* opts);
void print_help();

/*TODO get statistics on distortion (expected O(d))*/
int main(int argc, char **argv) {
    int i, j, err;
    string_t original;
    string_t mutated;
    xoshiro256pp_state_t state;
    diff_t edit_distance;
    multiple_embeddings_result_t multiple_stats;
    opt_t opts;

    assert(argv);

    edit_distance = 0;
    err = 0;
    if (!err) err = parse_options(argc, argv, &opts);
    if (!err) xoshiro256pp_seed_state(&state, opts.seed);
    if (!err) err = string_create(&original, opts.sequence_length);
    if (!err) err = string_create(&mutated, opts.sequence_length);
    if (!err) err = get_random_string(&state, &original, opts.sequence_length);
    for (i = 0; i < opts.mutation_trials && !err; ++i) {
        len_t max_len;
        if (!err) err = mutate(&state, &original, opts.mutation_probability, opts.indel_fraction, opts.extension_probability, &mutated);
        if (!err) err = compute_edit_distance(original.payload, original.size, mutated.payload, mutated.size, &edit_distance);
        // fprintf(stderr, "\n%.*s\n%.*s\n\n", original.size, original.payload, mutated.size, mutated.payload);
        // fprintf(stderr, "original.size = %u | mutated.size = %u\n", original.size, mutated.size);
        // fprintf(stderr, "edit distance = %lu\n", edit_distance);
        if (!err) err = multiple_embeddings(edit_distance, &original, &mutated, opts.embedding_trials, &multiple_stats);
        if (!err) {
            fprintf(stdout, "%lu,%u,%u,%f,%u,%u,%f\n", 
                edit_distance, 
                multiple_stats.min3N, 
                multiple_stats.max3N, 
                multiple_stats.avg3N,
                multiple_stats.min2N,
                multiple_stats.max2N,
                multiple_stats.avg2N);
        }
    }
    
    string_destroy(&original);
    string_destroy(&mutated);
    if (err) {
        fprintf(stderr, "Error code %d\n", err);
        return 1;
    }
    return 0;
}

int parse_options(int argc, char **argv, opt_t* opts) {
    ketopt_t kopt;
    int i, c;

    assert(opts);

    kopt = KETOPT_INIT;
    opts->sequence_length = 0;
    opts->mutation_trials = 0;
    opts->embedding_trials = 0;
    opts->seed = 42;
    opts->mutation_probability = 0;
    opts->indel_fraction = 0;
    opts->extension_probability = 0;

    while((c = ketopt(&kopt, argc, argv, 1, "l:n:b:s:m:f:e:", NULL)) >= 0) {
        if (c == 'l') opts->sequence_length = strtoul(kopt.arg, NULL, 10);
        else if (c == 'n') opts->mutation_trials = strtoul(kopt.arg, NULL, 10);
        else if (c == 'b') opts->embedding_trials = strtoul(kopt.arg, NULL, 10);
        else if (c == 's') opts->seed = strtoul(kopt.arg, NULL, 10);
        else if (c == 'm') opts->mutation_probability = strtod(kopt.arg, NULL);
        else if (c == 'f') opts->indel_fraction = strtod(kopt.arg, NULL);
        else if (c == 'e') opts->extension_probability = strtod(kopt.arg, NULL);
        else if (c == '?') {
            fprintf(stderr, "unknown opt: -%c\n", kopt.opt ? kopt.opt : ':');
            return 1;
        } else if (c == ':') {
            fprintf(stderr, "missing arg: -%c\n", kopt.opt ? kopt.opt : ':');
            return 1;
        } else {
            print_help();
            return 1;
        }
    }
    
    return 0;
}

void print_help() {
    /**/
}
