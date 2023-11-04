#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include "../include/exceptions.h"
#include "../include/CGK.h"

#define MASK_LOW32 0x20
#define BIT_MASK 0x1

int cgk_embed_create(len_t embedding_length, embedding_t* embedding) {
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

int cgk_embed_str_3N(string_t* str, embedding_t* embedded, seed_t seed) {
    xoshiro128pp_state_t state;
    xoshiro128pp_t buffer;
    idx_t i, j;

    assert(str);
    assert(embedded);
    assert(embedded->size >= 3 * str->size);
    
    xoshiro128pp_seed_state(&state, seed);
    for(i = 0, j = 0; i < embedded->size; ++i) {
        if (!(i & MASK_LOW32)) buffer = xoshiro128pp_next(&state); // get bitarray chunk 
        if (j < str->size) {
            embedded->payload[i] = str->payload[j];
        } else {
            embedded->payload[i] = '\0';
        }
        j += buffer & BIT_MASK;
        buffer >>= 1;
    }
    return OK;
}

int cgk_embed_str_2N(string_t* str, embedding_t* embedded, seed_t seed) {
    xoshiro128pp_state_t state;
    xoshiro128pp_t buffer;
    idx_t i, j;

    assert(str);
    assert(embedded);
    assert(embedded->size >= 2 * str->size);

    xoshiro128pp_seed_state(&state, seed);
    for(i = 0, j = 0; j < str->size; ++j) {
        if (!(i & MASK_LOW32)) buffer = xoshiro128pp_next(&state); // get bitarray chunk
        embedded->payload[i++] = str->payload[j];
        if (buffer & BIT_MASK) embedded->payload[i++] = str->payload[j];
        buffer >>= 1;
    }
    ++i;
    if (i) for (; i < embedded->size; ++i) embedded->payload[i] = '\0';

    return OK;
}

int cgk_compare_embedded(embedding_t* embedding1, embedding_t* embedding2, len_t* hamming_distance) {
    len_t i;
    char c;

    assert(embedding1);
    assert(embedding2);
    assert(hamming_distance);

    /*
    if (embedding1->size != embedding2->size) {
        fprintf(stderr, "[cgk compare] embedding of different lengths");
        return RUNTIME_ERROR;
    }
    */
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
        // fprintf(stderr, "%c =?= %c (i = %u)\n", c, c2, i);
        *hamming_distance += c != c2;
        if (c == '\0' && c2 == '\0') i = embedding2->size; /*break this for and skip the next*/
    }
    while(i < embedding2->size && (c = embedding2->payload[i]) != '\0') {
        // fprintf(stderr, "c = %c at i = %u\n", c, i);
        ++(*hamming_distance);
        ++i;
    }

    return OK;
}
