#ifndef CGK_H
#define CGK_H

#include "../include/xoshiro128++.h"
#include "../include/string_type.h"

typedef unsigned int idx_t;
typedef xoshiro128pp_seed_t seed_t;

typedef struct {
    char* payload;
    len_t size;
} embedding_t;

int cgk_embed_create(len_t embedding_length, embedding_t* embedding);
int cgk_embed_destroy(embedding_t* embedding);
int cgk_embed_str_3N(string_t* str, embedding_t* embedded, seed_t seed);
int cgk_embed_str_2N(string_t* str, embedding_t* embedded, seed_t seed);
int cgk_compare_embedded(embedding_t* embedding1, embedding_t* embedding2, len_t* hamming_distance);
int cgk_compare_fast(embedding_t* embedding, string_t* str, len_t seed);

#endif
