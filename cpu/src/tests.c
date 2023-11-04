#include <assert.h>
#include <stdio.h>
#include "../include/tests.h"
#include "../include/exceptions.h"
#include "../../dpu/include/CGK.h"

int multiple_embeddings(len_t true_ed, string_t* original, string_t* mutated, len_t trials, multiple_embeddings_result_t* stats) {
    int i, err;
    embedding_t oemb3, memb3, oemb2, memb2;
    len_t hdist3, hdist2, min_2N_distance, min_3N_distance;

    assert(original);
    assert(mutated);
    assert(stats);

    stats->min2N = stats->min3N = LEN_MAX;
    stats->max2N = stats->max3N = 0;
    stats->avg2N = stats->avg3N = 0;
    err = OK;
    if (!err) err = cgk_embed_create(3*original->size, &oemb3);
    if (!err) err = cgk_embed_create(3*mutated->size, &memb3);
    if (!err) err = cgk_embed_create(2*original->size, &oemb2);
    if (!err) err = cgk_embed_create(2*mutated->size, &memb2);
    for(i = 0; i < trials; ++i) {
        if (!err) err = cgk_embed_str_3N(original, &oemb3, i);
        if (!err) err = cgk_embed_str_3N(mutated, &memb3, i);
        if (!err) err = cgk_compare_embedded(&oemb3, &memb3, &hdist3);
        // fprintf(stderr, "%.*s\n", oemb3.size, oemb3.payload);
        // fprintf(stderr, "%.*s\n", memb3.size, memb3.payload);
        // fprintf(stderr, "3N comparison done: %u\n", hdist3);
        if (!err) err = cgk_embed_str_2N(original, &oemb2, i);
        if (!err) err = cgk_embed_str_2N(mutated, &memb2, i);
        if (!err) err = cgk_compare_embedded(&oemb2, &memb2, &hdist2);
        // fprintf(stderr, "2N comparison done: %u\n", hdist2);
        if (stats->min2N > hdist2) stats->min2N = hdist2;
        if (stats->min3N > hdist3) stats->min3N = hdist3;
        if (stats->max2N < hdist2) stats->max2N = hdist2;
        if (stats->max3N < hdist3) stats->max3N = hdist3;
        stats->avg2N += hdist2;
        stats->avg3N += hdist3;
    }
    cgk_embed_destroy(&oemb3);
    cgk_embed_destroy(&memb3);
    cgk_embed_destroy(&oemb2);
    cgk_embed_destroy(&memb2);
    stats->avg2N /= trials;
    stats->avg3N /= trials;
    return err;
}
