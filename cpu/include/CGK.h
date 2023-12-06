#ifndef CGK_H
#define CGK_H

#include "../../bundled/xoshiro128++/include/xoshiro128++.h"
#include "string_impl.h"

// typedef unsigned int idx_t;
typedef xoshiro128pp_seed_t seed_t;

typedef struct {
    char* payload;
    len_t size;
} embedding_t;

int cgk_embed_create(len_t embedding_length, embedding_t* embedding);
int cgk_embed_destroy(embedding_t* embedding);
int cgk_3N_embed_str(char* str, len_t size, embedding_t* embedded, seed_t seed);
int cgk_2N_embed_str(char* str, len_t size, embedding_t* embedded, seed_t seed);
int cgk_compare_embedded(embedding_t* embedding1, embedding_t* embedding2, len_t* hamming_distance);
int cgk_3N_compare_fast(char* str1, len_t size1, char* str2, len_t size2, len_t seed, len_t* hamming_distance);
int cgk_2N_compare_fast(char* str1, len_t size1, char* str2, len_t size2, len_t seed, len_t* hamming_distance);

#endif
