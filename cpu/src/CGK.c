#include <assert.h>
#include <stdlib.h>

#include "../include/exceptions.h"
#include "../include/CGK.h"

#include <stdio.h>

#define MASK_LOW32 0x1F /* 32 - 1 = 0x20 - 1 */
#define BIT_MASK 0x1

static size_t max_len(size_t l1, size_t l2) {
    return l1 > l2 ? l1 : l2;
}

static size_t min_len(size_t l1, size_t l2) {
    return l1 < l2 ? l1 : l2;
}

int cgk_embed_create(size_t embedding_length, embedding_t* embedding) {
    assert(embedding);
    embedding->size = embedding_length;
    embedding->payload = (char*) malloc(embedding_length);
    if (embedding->payload == NULL) return MALLOC_ERROR;
    return OK;
}

int cgk_embed_destroy(embedding_t* embedding) {
    assert(embedding);
    if (embedding->payload != NULL) free(embedding->payload);
    embedding->payload = NULL;
    embedding->size = 0;
    return OK;
}

int cgk_3N_embed_str(char* str, size_t size, embedding_t* embedded, seed_t seed) {
    xoshiro128pp_state_t state;
    xoshiro128pp_t buffer[4];
    size_t i, j, k;
    unsigned char c;

    assert(str);
    assert(embedded);
    assert(embedded->size >= 3 * size);
    
    xoshiro128pp_seed_state(&state, seed);
    j = 0;
    for(i = 0; i < embedded->size; ++i) {
        if (!(i & MASK_LOW32)) {
            #pragma unroll
            for(k = 0; k < 4; ++k) buffer[k] = xoshiro128pp_next(&state); // get bitarray chunk 
        }
        c = str[j];
        embedded->payload[i] = j < size ? c : '\0';
        j += buffer[(c >> 1) & 0x03] & BIT_MASK;
        #pragma unroll
        for(k = 0; k < 4; ++k) buffer[k] >>= 1;
    }
    return OK;
}

int cgk_2N_embed_str(char* str, size_t size, embedding_t* embedded, seed_t seed) {
    xoshiro128pp_state_t state;
    xoshiro128pp_t buffer[4];
    size_t i, j, k;
    unsigned char c;

    assert(str);
    assert(embedded);
    assert(embedded->size >= 2 * size);

    xoshiro128pp_seed_state(&state, seed);
    #pragma unroll
    for(k = 0; k < 4; ++k) buffer[k] = xoshiro128pp_next(&state); /* init first chunk of random bitvector */
    for(i = 0, j = 0; j < size; ++j) {
        c = str[j];
        if (buffer[(c >> 1) & 0x03] & BIT_MASK) { /* doubling the current char depends on the current i position */
            embedded->payload[i++] = c;
            if (!(i & MASK_LOW32)) {
                #pragma unroll
                for(k = 0; k < 4; ++k) buffer[k] = xoshiro128pp_next(&state); /* get new bitarray chunk */
            } else {
                #pragma unroll
                for(k = 0; k < 4; ++k) buffer[k] >>= 1;
            }
        }

        embedded->payload[i++] = c; /* we always output at least one copy */

        if (!(i & MASK_LOW32)) { /* everytime we update i we have to update the buffer too*/
            #pragma unroll
            for(k = 0; k < 4; ++k) buffer[k] = xoshiro128pp_next(&state); /* get new bitarray chunk */
        } else {
            #pragma unroll
            for(k = 0; k < 4; ++k) buffer[k] >>= 1;
        }
    }
    if (i) for (; i < embedded->size; ++i) embedded->payload[i] = '\0';

    return OK;
}

int cgk_compare_embedded(embedding_t* embedding1, embedding_t* embedding2, size_t* hamming_distance) {
    size_t i;
    char c;

    assert(embedding1);
    assert(embedding2);
    assert(hamming_distance);

    if (embedding1->size > embedding2->size) {
        embedding_t* dummy = embedding1;
        embedding1 = embedding2;
        embedding2 = dummy;
    } /*embedding1 is always the shorter one*/
    *hamming_distance = 0;

    for(i = 0; i < embedding1->size; ++i) {
        char c2;
        c = embedding1->payload[i];
        c2 = embedding2->payload[i];
        *hamming_distance += c != c2;
        if (c == '\0' && c2 == '\0') i = embedding2->size; /*break this for and skip the next*/
    }
    while(i < embedding2->size && (c = embedding2->payload[i]) != '\0') {
        ++(*hamming_distance);
        ++i;
    }

    return OK;
}

int cgk_3N_compare_fast(char* str1, size_t size1, char* str2, size_t size2, size_t seed, size_t* hamming_distance) {
    xoshiro128pp_state_t state;
    xoshiro128pp_t buffer[4];
    size_t emb_size1, emb_size2, i, idx1, idx2, k;
    char c1, c2;

    assert(str1);
    assert(str2);
    assert(hamming_distance);
    // fprintf(stderr, "%.*s\n%.*s\n (%llu vs %llu)\n", size1, str1, size2, str2, size1, size2);

    *hamming_distance = 0;
    emb_size1 = (size1 << 1) + size1;
    emb_size2 = (size2 << 1) + size2;

    i = 0;
    idx1 = idx2 = 0;
    c1 = c2 = 'N';
    xoshiro128pp_seed_state(&state, seed);
    while(c1 != '\0' || c2 != '\0') {
        if (!(i & MASK_LOW32)) {
            #pragma unroll
            for(k = 0; k < 4; ++k) buffer[k] = xoshiro128pp_next(&state); // get bitarray chunk 
        }
        fprintf(stderr, "Accessing str1[%llu] at %p\n", idx1, &str1[idx1]);
        fprintf(stderr, "Accessing str2[%llu] at %p\n", idx2, &str2[idx2]);
        c1 = (i < emb_size1 && idx1 < size1) ? str1[idx1] : '\0';
        c2 = (i < emb_size2 && idx2 < size2) ? str2[idx2] : '\0';
        if (c1 != c2) ++(*hamming_distance);

        idx1 += buffer[(c1 >> 1) & 0x03] & BIT_MASK;
        idx2 += buffer[(c2 >> 1) & 0x03] & BIT_MASK;

        #pragma unroll
        for(k = 0; k < 4; ++k) buffer[k] >>= 1;
        ++i;
    }
    return OK;
}

#define TRUE 1
#define FALSE 0

typedef enum {GENERATE, GENERATE_AND_SHIFT, DOUBLE_SHIFT, SHIFT} buffer_action_t;

typedef struct {
    xoshiro128pp_state_t rnd_state;
    xoshiro128pp_t buffer[4];
    size_t idx, r;
    unsigned char c, doubling, buffer_action;
} cgk_2N_state_t;

void cgk_2N_state_init(cgk_2N_state_t* state, size_t seed) {
    assert(state);
    xoshiro128pp_seed_state(&state->rnd_state, seed);
    state->c = 'N';
    state->idx = 0;
    state->r = 0;
    state->doubling = FALSE;
    state->buffer_action = GENERATE;
}

void cgk_2N_state_update(cgk_2N_state_t* state) {
    size_t k;
    assert(state);
    if (state->c != '\0') {
        if (state->doubling) {
            state->doubling = FALSE;
            ++state->idx;
            /* check if the buffer needs to be regenerated at each increment */
            state->buffer_action = DOUBLE_SHIFT; /* default action if we don't need to regenerate the buffer */
            ++state->r;
            if (!(state->r & MASK_LOW32)) state->buffer_action = GENERATE_AND_SHIFT;
            ++state->r;
            if (!(state->r & MASK_LOW32)) state->buffer_action = GENERATE;
        } else {
            switch (state->buffer_action) {
                case GENERATE_AND_SHIFT:
                case GENERATE:
                    #pragma unroll
                    for(k = 0; k < 4; ++k) state->buffer[k] = xoshiro128pp_next(&state->rnd_state); /* get bitarray chunk */
                    if (state->buffer_action == GENERATE_AND_SHIFT) {
                        state->buffer_action = SHIFT; /* duplicated line here otherwise goto never done */
                        goto SHIFT_LINE; /* if we also have to shift, jump to the shift part */
                    }
                    state->buffer_action = SHIFT;
                    break;
                case DOUBLE_SHIFT:
                    #pragma unroll
                    for(k = 0; k < 4; ++k) state->buffer[k] >>= 1;
            SHIFT_LINE:
                case SHIFT:
                    #pragma unroll
                    for(k = 0; k < 4; ++k) state->buffer[k] >>= 1;
            }
            // fprintf(stderr, "buffer: [%u, %u, %u, %u]", state->buffer[0], state->buffer[1], state->buffer[2], state->buffer[3]);
            if (state->buffer[(state->c >> 1) & 0x03] & BIT_MASK) {
                state->doubling = TRUE;
            } else {
                ++state->idx;
                ++state->r;
                if (!(state->r & MASK_LOW32)) state->buffer_action = GENERATE;
                else state->buffer_action = SHIFT;
            }
        }
    }
}

int cgk_2N_compare_fast(char* str1, size_t size1, char* str2, size_t size2, size_t seed, size_t* hamming_distance) {
    cgk_2N_state_t s1, s2;

    assert(str1);
    assert(str2);
    assert(hamming_distance);

    *hamming_distance = 0;

    cgk_2N_state_init(&s1, seed);
    cgk_2N_state_init(&s2, seed);
    while((s1.idx < size1 || s2.idx < size2) && (s1.c != '\0' || s2.c != '\0')) {
        s1.c = s1.idx < size1 ? str1[s1.idx] : '\0';
        s2.c = s2.idx < size2 ? str2[s2.idx] : '\0';
        if (s1.c != s2.c) ++(*hamming_distance);

        cgk_2N_state_update(&s1);
        cgk_2N_state_update(&s2);
    }

    return OK;
}
