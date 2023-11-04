#ifndef RND_UTILS_H
#define RND_UTILS_H

#include "../../bundled/xoshiro256++/include/xoshiro256++.h"

void set_random_seed(xoshiro256pp_state_t* state, uint64_t seed);
double random_probability(xoshiro256pp_state_t* state);
uint64_t random_unsigned_long(xoshiro256pp_state_t* state, uint64_t max);

#endif
