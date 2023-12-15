#ifndef STRING_UTILS_H
#define STRING_UTILS_H

#include "string_impl.h"
#include "rnd_utils.h"

int get_random_string(xoshiro256pp_state_t* state, string_t* s, len_t l);

#endif
