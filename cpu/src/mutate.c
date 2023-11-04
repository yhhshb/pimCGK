#include <assert.h>
#include <stdio.h>
#include "../include/mutate.h"
#include "../include/exceptions.h"
#include "../include/constants.h"

typedef enum {SUBSTITUTION, INSERTION, DELETION, IDENTITY} mtype_t;

int mutate(xoshiro256pp_state_t* state, string_t* str, float mut_rate, float indel_fraction, float ext_prob, string_t* mutated) {
    len_t i, j, indel_len, substitutions, insertions, deletions, total_indel_len;
    mtype_t indel_type;

    assert(state);
    assert(str);
    assert(mutated);
    assert(mut_rate <= 1 && mut_rate >= 0);
    assert(indel_fraction <= 1 && indel_fraction >= 0);
    assert(ext_prob <= 1 && ext_prob >= 0);

    indel_type = IDENTITY;
    indel_len = 0;
    substitutions = 0;
    insertions = 0;
    deletions = 0;
    total_indel_len = 0;
    mutated->size = 0;

    for(i = 0; i < str->size; ++i) {
        char c;
        c = enc_nuc_table[str->payload[i]];
        if (indel_len == 0 && c < 4 && random_probability(state) < mut_rate) {
            if (random_probability(state) >= indel_fraction) { /*substitution*/
                float r;
                r = random_probability(state);
                c = (c + (int)(r * 3.0 + 1)) & 3;
                indel_type = SUBSTITUTION;
                ++substitutions;
            } else { /*indel*/
                indel_len = 1;
                while(random_probability(state) < ext_prob) ++indel_len;
                if (random_probability(state) < 0.5) { /*deletion*/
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
                    fprintf(stderr, "Random DNA index should be < 4\n");
                    return RUNTIME_ERROR;
                }
                string_push_back(mutated, dec_nuc_table[idx]);
            }
            indel_len = 0;
            break;

        case DELETION:
            --indel_len;
            break;

        case IDENTITY:
        case SUBSTITUTION:
            string_push_back(mutated, dec_nuc_table[c]);
            break;
        
        default:
            fprintf(stderr, "[mutate] This should never happen\n");
            return RUNTIME_ERROR;
            break;
        }
        if (indel_len == 0) indel_type = IDENTITY;
    }

    return OK;
}
