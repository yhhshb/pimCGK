#ifndef MUTATE_H
#define MUTATE_H

#include "../../dpu/include/string_type.h"
#include "../include/rnd_utils.h"

int mutate(xoshiro256pp_state_t* state, char* str, size_t size, float mut_rate, float indel_fraction, float ext_prob, string_t* mutated);

#endif
