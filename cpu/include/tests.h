#ifndef TESTS_H
#define TESTS_H

#include <time.h>
#include "string_utils.h"
#include "../include/utils.h"

typedef struct {
    len_t min2N, max2N;
    len_t min3N, max3N;
    double avg2N, avg3N;
    double avg2Ndistorsion, avg3Ndistorsion;
    double p2Nsignificants, p3Nsignificants; /* percentage of errors depassing true_ed**2 */
    clock_t time2N, time3N;
    clock_t time2N_fast, time3N_fast;
} multiple_embeddings_result_t;

int tests_main(int argc, char **argv);
void multiple_embeddings_result_init(multiple_embeddings_result_t* r);
int multiple_embeddings(len_t true_ed, string_t* str1, string_t* str2, len_t trials, unsigned int c, multiple_embeddings_result_t* stats);
int parse_tests_options(int argc, char **argv, opt_t* opts);
void print_tests_help();

#endif
