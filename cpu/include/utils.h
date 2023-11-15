#ifndef UTILS_H
#define UTILS_H

#include <stddef.h>
#include <time.h>
#include "../include/string_utils.h"

typedef struct {
    len_t sequence_length;
    size_t mutation_trials;
    size_t embedding_trials;
    uint64_t seed;
    double mutation_probability;
    double indel_fraction;
    double extension_probability;
} opt_t;

unsigned long absl(long a);

size_t get_timediff(clock_t start, clock_t stop);

#endif
