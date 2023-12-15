#include <assert.h>
#include "../include/string_utils.h"
#include "../include/exceptions.h"
#include "../include/constants.h"

int get_random_string(xoshiro256pp_state_t* state, string_t* s, len_t l) {
    len_t i;
    int err;
    assert(state);
    assert(s);
    err = string_resize(s, l);
    if (err) return err;
    for (i = 0; i < l; ++i) {
        len_t idx;
        idx = random_unsigned_long(state, 4);
        assert(idx < 4);
        s->payload[i] = dec_nuc_table[idx];
    }
    return OK;
}
