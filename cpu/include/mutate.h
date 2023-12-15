#ifndef MUTATE_H
#define MUTATE_H

#include "../include/rnd_utils.h"

int mutate(
    xoshiro256pp_state_t* state, 
    char** buffer_start, 
    size_t* buffer_length,
    size_t original_size, 
    float mut_rate, 
    float indel_fraction, 
    float ext_prob,
    size_t mutated_offset, 
    size_t* mutated_size
);

int get_random_string(
    xoshiro256pp_state_t* state, 
    char* s, 
    size_t l
);

char* update_buffer(
    char* buffer_start, 
    size_t* buffer_length,
    size_t insertion_offset
);

#endif
