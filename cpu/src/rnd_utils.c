#include "../../debug_option.h"
#include <assert.h>
#include <stdint.h>
#include "../include/rnd_utils.h"
#include "../../bundled/fastrange/include/fastrange.h"

void set_random_seed(xoshiro256pp_state_t* state, uint64_t seed) {
    assert(state);
    xoshiro256pp_seed_state(state, seed);
}

double random_probability(xoshiro256pp_state_t* state) {
    return ((double) random_unsigned_long(state, UINT64_MAX)) / UINT64_MAX;
}

uint64_t random_unsigned_long(xoshiro256pp_state_t* state, uint64_t max) {
    assert(state);
    return (uint64_t) fastrange64(xoshiro256pp_next(state), max);
}
