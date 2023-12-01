#ifndef XOSHIRO128PP_H
#define XOSHIRO128PP_H 

#include <stdint.h>

typedef uint32_t xoshiro128pp_seed_t;
typedef uint32_t xoshiro128pp_t;

typedef struct  {
    uint32_t s[4];
} xoshiro128pp_state_t;

void xoshiro128pp_seed_state(xoshiro128pp_state_t* state, xoshiro128pp_seed_t seed);
uint32_t xoshiro128pp_next(xoshiro128pp_state_t* state);
void xoshiro128pp_jump(xoshiro128pp_state_t* state);
void xoshiro128pp_long_jump(xoshiro128pp_state_t* state);

#endif
