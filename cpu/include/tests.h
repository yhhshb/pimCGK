#ifndef TESTS_H
#define TESTS_H

#include "string_utils.h"

typedef struct {
    len_t min2N, max2N;
    len_t min3N, max3N;
    double avg2N, avg3N;
} multiple_embeddings_result_t;

int multiple_embeddings(len_t true_ed, string_t* str1, string_t* str2, len_t trials, multiple_embeddings_result_t* stats);

#endif
