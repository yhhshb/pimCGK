#include "../../debug_option.h"
#define _POSIX_C_SOURCE 199309L
#include <time.h>
#undef _POSIX_C_SOURCE
#include <limits.h>
#include <stdlib.h>
#include <stdio.h>
#include <assert.h>
#include "../include/tests.h"
#include "../include/exceptions.h"
#include "../include/utils.h"
#include "../include/mutate.h"
#include "../include/edit_distance.h"
#include "../../cpu/include/CGK.h"
#include "../../bundled/klib/include/ketopt.h"

typedef struct {
    size_t sequence_length;
    size_t mutation_trials;
    size_t embedding_trials;
    uint64_t seed;
    double mutation_probability;
    double indel_fraction;
    double extension_probability;
} opt_t;

typedef struct {
    size_t min2N, max2N;
    size_t min3N, max3N;
    double avg2N, avg3N;
    double avg2Ndistorsion, avg3Ndistorsion;
    double p2Nsignificants, p3Nsignificants; /* percentage of errors depassing true_ed**2 */
    size_t time2N, time3N;
    size_t time2N_fast, time3N_fast;
} multiple_embeddings_result_t;

void print_tests_help();
int parse_test_options(int argc, char **argv, opt_t* opts);
int multiple_embeddings(size_t true_ed, char* str1, size_t len1, char* str2, size_t len2, size_t trials, unsigned int c, multiple_embeddings_result_t* stats);
void multiple_embeddings_result_init(multiple_embeddings_result_t* r);

int tests_main(int argc, char **argv) {
    int i, j, err;
    char *original, *mutated;
    size_t original_length, mutated_length;
    multiple_embeddings_result_t multiple_stats;
    xoshiro256pp_state_t state;
    diff_t edit_distance;
    size_t ed_time;
    opt_t opts;
    struct timespec start, stop;
    
    assert(argv);

    edit_distance = 0;
    err = 0;
    if (!err) err = parse_test_options(argc, argv, &opts);
    if (!err) xoshiro256pp_seed_state(&state, opts.seed);
    if (!err) original = (char*)malloc(opts.sequence_length * 10);
    if (!err && original == NULL) err = MALLOC_ERROR;
    if (!err) err = get_random_string(&state, original, opts.sequence_length);
    fprintf(stdout, "ED,ED time,3N min,3N avg,3N max,3N time,3N (online) time,3N distorsion,3N significant %%,2N min,2N avg,2N max,2N time,2N (online) time,2N distorsion,2N significant %%\n");
    for (i = 0; i < opts.mutation_trials && !err; ++i) {
        size_t max_len;
        if (!err) err = mutate(&state, &original, &max_len, opts.sequence_length, opts.mutation_probability, opts.indel_fraction, opts.extension_probability, opts.sequence_length, &mutated_length);
        mutated = original + opts.sequence_length;
        if (!err) err = clock_gettime(CLOCK_MONOTONIC, &start);
        if (!err) err = compute_edit_distance(original, original_length, mutated, mutated_length, &edit_distance);
        if (!err) err = clock_gettime(CLOCK_MONOTONIC, &stop);
        ed_time = get_timediff(start, stop);
        // fprintf(stderr, "\n%.*s\n%.*s\n\n", original_length, original, mutated_length, mutated);
        // fprintf(stderr, "original_length = %u | mutated_length = %u\n", original_length, mutated_length);
        // fprintf(stderr, "edit distance = %lu\n", edit_distance);
        /* 144 is the constant c from the paper: P[H_d(emb(x), emb(y)) < c * E_d(x, y)] >= 1 - 12/sqrt(c) - O(1/n)*/
        if (!err) err = multiple_embeddings(edit_distance, original, original_length, mutated, mutated_length, opts.embedding_trials, 144, &multiple_stats);
        if (!err) {
            fprintf(stdout, "%lu,%lu,%lu,%.2f,%lu,%lu,%lu,%.2f,%.2f,%lu,%.2f,%lu,%lu,%lu,%.2f,%.2f\n", 
                edit_distance, 
                ed_time,
                multiple_stats.min3N, 
                multiple_stats.avg3N,
                multiple_stats.max3N,
                multiple_stats.time3N,
                multiple_stats.time3N_fast,
                multiple_stats.avg3Ndistorsion,
                multiple_stats.p3Nsignificants,
                multiple_stats.min2N,
                multiple_stats.avg2N,
                multiple_stats.max2N,
                multiple_stats.time2N,
                multiple_stats.time2N_fast,
                multiple_stats.avg2Ndistorsion,
                multiple_stats.p2Nsignificants
            );
        }
        if (!err) { /*stats on distorsion*/
            
        }
    }
    
    free(original);
    if (err) {
        fprintf(stderr, "Error code %d\n", err);
        return 1;
    }
    return 0;
}

void multiple_embeddings_result_init(multiple_embeddings_result_t* stats) {
    assert(stats);
    stats->min2N = stats->min3N = SIZE_MAX;
    stats->max2N = stats->max3N = 0;
    stats->avg2N = stats->avg3N = 0;
    stats->avg2Ndistorsion = stats->avg3Ndistorsion = 0;
    stats->p2Nsignificants = stats->p3Nsignificants = 0;
    stats->time2N = stats->time3N = 0;
    stats->time2N_fast = stats->time3N_fast = 0;
}

int multiple_embeddings(size_t true_ed, char* original, size_t original_length, char* mutated, size_t mutated_length, size_t trials, unsigned int c, multiple_embeddings_result_t* stats) {
    int i, err;
    embedding_t oemb3, memb3, oemb2, memb2;
    size_t hdist3, hdist2, hdist3_fast, hdist2_fast, min_2N_distance, min_3N_distance;
    struct timespec start, stop;

    assert(original);
    assert(mutated);
    assert(stats);

    multiple_embeddings_result_init(stats);
    err = OK;
    if (!err) err = cgk_embed_create(3*original_length, &oemb3);
    if (!err) err = cgk_embed_create(3*mutated_length, &memb3);
    if (!err) err = cgk_embed_create(2*original_length, &oemb2);
    if (!err) err = cgk_embed_create(2*mutated_length, &memb2);
    // fprintf(stderr, "%.*s\n", original_length, original);
    // fprintf(stderr, "%.*s\n", mutated_length, mutated);
    assert(original_length < INT_MAX);
    assert(mutated_length < INT_MAX);
    for(i = 0; i < trials; ++i) {
        /*-- 3N embedding*/
        if (!err) err = clock_gettime(CLOCK_MONOTONIC, &start);
        if (!err) err = cgk_3N_embed_str(original, original_length, &oemb3, i);
        if (!err) err = cgk_3N_embed_str(mutated,  mutated_length, &memb3, i);
        if (!err) err = cgk_compare_embedded(&oemb3, &memb3, &hdist3);
        if (!err) err = clock_gettime(CLOCK_MONOTONIC, &stop);
        stats->time3N += get_timediff(start, stop);
        if (!err && true_ed == 0 && hdist3 != 0) {
            fprintf(stderr, "Error: CGK 3N gives different embeddings for equal sequences\n");
            fprintf(stderr, "%.*s of size: %lu\n", (int)original_length, original, original_length);
            fprintf(stderr, "%.*s of size: %lu\n", (int)mutated_length, mutated, mutated_length);
            assert(oemb3.size < INT_MAX);
            assert(memb3.size < INT_MAX);
            fprintf(stderr, "%.*s\n", (int)oemb3.size, oemb3.payload);
            fprintf(stderr, "%.*s\n", (int)memb3.size, memb3.payload);
            err = RUNTIME_ERROR;   
        }

        /*-- 3N embedding (online/fast version)*/
        if (!err) err = clock_gettime(CLOCK_MONOTONIC, &start);
        if (!err) err = cgk_3N_compare_fast(original, original_length, mutated, mutated_length, i, &hdist3_fast);
        if (!err) err = clock_gettime(CLOCK_MONOTONIC, &stop);
        stats->time3N_fast += get_timediff(start, stop);
        if (!err && (hdist3 != hdist3_fast)) {
            fprintf(stderr, "3N distances do not match. normal: %lu, fast: %lu\n", hdist3, hdist3_fast);
            assert(oemb3.size < INT_MAX);
            assert(memb3.size < INT_MAX);
            fprintf(stderr, "%.*s\n", (int)oemb3.size, oemb3.payload);
            fprintf(stderr, "%.*s\n", (int)memb3.size, memb3.payload);
            fprintf(stderr, "3N comparison done: %lu\n", hdist3);
            err = RUNTIME_ERROR;
        }

        /*-- 2N embedding*/
        if (!err) err = clock_gettime(CLOCK_MONOTONIC, &start);
        if (!err) err = cgk_2N_embed_str(original, original_length, &oemb2, i);
        if (!err) err = cgk_2N_embed_str(mutated, mutated_length,  &memb2, i);
        if (!err) err = cgk_compare_embedded(&oemb2, &memb2, &hdist2);
        if (!err) err = clock_gettime(CLOCK_MONOTONIC, &stop);
        stats->time2N += get_timediff(start, stop);
        if (!err && true_ed == 0 && hdist2 != 0) {
            fprintf(stderr, "Error: CGK 2N gives different embeddings for equal sequences\n");
            assert(oemb2.size < INT_MAX);
            assert(memb2.size < INT_MAX);
            fprintf(stderr, "%.*s of size: %lu\n", (int)original_length, original, original_length);
            fprintf(stderr, "%.*s of size: %lu\n", (int)mutated_length, mutated, mutated_length);
            fprintf(stderr, "%.*s of size: %lu\n", (int)oemb2.size, oemb2.payload, oemb2.size);
            fprintf(stderr, "%.*s of size: %lu\n", (int)memb2.size, memb2.payload, memb2.size);
            err = RUNTIME_ERROR;   
        }

        /*-- 2N embedding (online/fast version)*/
        if (!err) err = clock_gettime(CLOCK_MONOTONIC, &start);
        if (!err) err = cgk_2N_compare_fast(original, original_length, mutated, mutated_length, i, &hdist2_fast);
        if (!err) err = clock_gettime(CLOCK_MONOTONIC, &stop);
        stats->time2N_fast += get_timediff(start, stop);
        if (!err && (hdist2 != hdist2_fast)) {
            fprintf(stderr, "2N distances do not match. normal: %lu, fast: %lu\n", hdist2, hdist2_fast);
            assert(oemb2.size < INT_MAX);
            assert(memb2.size < INT_MAX);
            fprintf(stderr, "%.*s\n", (int)oemb2.size, oemb2.payload);
            fprintf(stderr, "%.*s\n", (int)memb2.size, memb2.payload);
            fprintf(stderr, "2N comparison done: %lu\n", hdist2);
            err = RUNTIME_ERROR;
        }

        /* Collecting statistics */
        if (!err) {
            if (stats->min2N > hdist2) stats->min2N = hdist2;
            if (stats->min3N > hdist3) stats->min3N = hdist3;
            if (stats->max2N < hdist2) stats->max2N = hdist2;
            if (stats->max3N < hdist3) stats->max3N = hdist3;
            stats->avg2N += hdist2;
            stats->avg3N += hdist3;
            stats->avg2Ndistorsion += absl((long)true_ed - hdist2);
            stats->avg3Ndistorsion += absl((long)true_ed - hdist3);
            stats->p2Nsignificants += hdist2 > (c * true_ed * true_ed) ? 1 : 0;
            stats->p3Nsignificants += hdist3 > (c * true_ed * true_ed) ? 1 : 0;
        }
    }
    cgk_embed_destroy(&oemb3);
    cgk_embed_destroy(&memb3);
    cgk_embed_destroy(&oemb2);
    cgk_embed_destroy(&memb2);
    if (!err) {
        stats->avg2N /= trials;
        stats->avg3N /= trials;
        stats->avg2Ndistorsion = stats->avg2Ndistorsion / trials;
        stats->avg3Ndistorsion = stats->avg3Ndistorsion / trials;
        stats->p2Nsignificants = stats->p2Nsignificants / trials * 100;
        stats->p3Nsignificants = stats->p3Nsignificants / trials * 100;
        stats->time2N /= trials;
        stats->time3N /= trials;
        stats->time2N_fast /= trials;
        stats->time3N_fast /= trials;
    }
    return err;
}

int parse_test_options(int argc, char **argv, opt_t* opts) {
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

    while((c = ketopt(&kopt, argc, argv, 1, "l:n:b:s:m:f:e:h", NULL)) >= 0) {
        if (c == 'l') opts->sequence_length = strtoul(kopt.arg, NULL, 10);
        else if (c == 'n') opts->mutation_trials = strtoul(kopt.arg, NULL, 10);
        else if (c == 'b') opts->embedding_trials = strtoul(kopt.arg, NULL, 10);
        else if (c == 's') opts->seed = strtoul(kopt.arg, NULL, 10);
        else if (c == 'm') opts->mutation_probability = strtod(kopt.arg, NULL);
        else if (c == 'f') opts->indel_fraction = strtod(kopt.arg, NULL);
        else if (c == 'e') opts->extension_probability = strtod(kopt.arg, NULL);
        else if (c == 'h') {
            print_tests_help();
            return 0;
        } else if (c == '?') {
            fprintf(stderr, "unknown opt: -%c\n", kopt.opt ? kopt.opt : ':');
            return 1;
        } else if (c == ':') {
            fprintf(stderr, "missing arg: -%c\n", kopt.opt ? kopt.opt : ':');
            return 1;
        } else {
            print_tests_help();
            return 1;
        }
    }
    
    return 0;
}

void print_tests_help() {
    fprintf(stderr, "Options:\n");
    fprintf(stderr, "\t-l : length of the strings [0]\n");
    fprintf(stderr, "\t-n : overall mutation trials [0]\n");
    fprintf(stderr, "\t-b : embedding trials for the same pair of sequences [0]\n");
    fprintf(stderr, "\t-s : seed [42]\n");
    fprintf(stderr, "\t-m : overall mutation probability for each trial [0] (0 <= m <= 1)\n");
    fprintf(stderr, "\t-f : indel fraction of the total mutations [0] (0 <= f <= 1)\n");
    fprintf(stderr, "\t-e : extension probability of each indel [0] (0 <= e <= 1)\n");
}
