#include <stdlib.h>
#include <stdio.h>
#include <assert.h>
#include "../include/mutate.h"
#include "../include/exceptions.h"
#include "../include/constants.h"

typedef enum {SUBSTITUTION, INSERTION, DELETION, IDENTITY} mtype_t;

char* update_buffer(
    char* buffer_start,
    size_t* buffer_length,
    size_t insertion_offset
) {
    if (insertion_offset >= *buffer_length) { /*realloc buffer*/
        fprintf(stderr, "Reallocating buffer\n");
        char* new_buf;
        while(insertion_offset >= *buffer_length) /*make sure the new allocated space covers the new position*/
            *buffer_length *= 2;
        new_buf = (char*)realloc(buffer_start, *buffer_length);
        /* if (new_buf == NULL) free(*buffer_start); let the caller deal with clean-ups */
        return new_buf;
    }
    return buffer_start;
}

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
) {
    size_t i, j, indel_len, substitutions, insertions, deletions, total_indel_len;
    uint64_t mut_thr, indel_thr, ext_thr;
    mtype_t indel_type;

    assert(state);
    assert(buffer_start && *buffer_start);
    assert(buffer_length);
    assert(mutated_size);
    assert(mut_rate <= 1 && mut_rate >= 0);
    assert(indel_fraction <= 1 && indel_fraction >= 0);
    assert(ext_prob <= 1 && ext_prob >= 0);

    indel_type = IDENTITY;
    indel_len = 0;
    substitutions = 0;
    insertions = 0;
    deletions = 0;
    total_indel_len = 0;
    *mutated_size = 0;

    mut_thr = (uint64_t)(mut_rate * UINT64_MAX);
    indel_thr = (uint64_t)(indel_fraction * UINT64_MAX);
    ext_thr = (uint64_t)(ext_prob * UINT64_MAX);

    for(i = 0; i < original_size; ++i) {
        char c;
        c = enc_nuc_table[(*buffer_start)[i]];
        if (indel_len == 0 && c < 4 && xoshiro256pp_next(state) < mut_thr) {
            if (xoshiro256pp_next(state) >= indel_thr) { /*substitution*/
                // float r;
                // r = random_probability(state);
                c = (c + (int)(random_unsigned_long(state, 4) * 3.0 + 1)) & 3;
                indel_type = SUBSTITUTION;
                ++substitutions;
            } else { /*indel*/
                indel_len = 1;
                while(xoshiro256pp_next(state) < ext_thr) ++indel_len;
                if (xoshiro256pp_next(state) < (UINT64_MAX >> 1)) { /*deletion*/
                    indel_type = DELETION;
                    ++deletions;
                    total_indel_len -= indel_len;
                } else { /*insertion*/
                    indel_type = INSERTION;
                    ++insertions;
                    total_indel_len += indel_len;
                }
            }
        }
        switch (indel_type)
        {
            case INSERTION:
                for(j = 0; j < indel_len; ++j) {
                    unsigned long long idx;
                    idx = random_unsigned_long(state, 4);
                    if (idx >= 4) {
                        // fprintf(stderr, "Random DNA index should be < 4\n");
                        return RUNTIME_ERROR;
                    }
                    // string_push_back(mutated, dec_nuc_table[idx]);
                    *buffer_start = update_buffer(*buffer_start, buffer_length, mutated_offset + *mutated_size);
                    if (*buffer_start == NULL) return MALLOC_ERROR;
                    *((*buffer_start) + mutated_offset + *mutated_size) = dec_nuc_table[idx];
                    ++(*mutated_size);
                }
                indel_len = 0;
                break;

            case DELETION:
                --indel_len;
                break;

            case IDENTITY:
            case SUBSTITUTION:
                // string_push_back(mutated, dec_nuc_table[c]);
                *buffer_start = update_buffer(*buffer_start, buffer_length, mutated_offset + *mutated_size);
                if (*buffer_start == NULL) return MALLOC_ERROR;
                *((*buffer_start) + mutated_offset + *mutated_size) = dec_nuc_table[c];
                ++(*mutated_size);
                break;
            
            default:
                // fprintf(stderr, "[mutate] This should never happen\n");
                return LOGIC_ERROR;
                break;
        }
        if (indel_len == 0) indel_type = IDENTITY;
    }

    return OK;
}

int get_random_string(xoshiro256pp_state_t* state, char* s, size_t l) {
    size_t i, idx;
    int err;
    assert(state);
    assert(s);
    for (i = 0; i < l; ++i) {
        idx = random_unsigned_long(state, 4);
        assert(idx < 4);
        s[i] = dec_nuc_table[idx];
    }
    return OK;
}
