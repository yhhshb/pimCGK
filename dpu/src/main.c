#include <stdbool.h>
#include <defs.h>
#include <alloc.h>
#include <barrier.h>
#include <mram.h>

#include "../../common_types.h"
#include "../../bundled/xoshiro128++/include/xoshiro128++.h"
#include "../include/mram_itr.h"

#define SEQREAD_CACHE_SIZE 1024

__mram_noinit char bucket[BUCKET_CAPACITY];
__mram_noinit len_t sizes[BUCKET_SIZES_CAPACITY];
// __mram_noinit metadata_t metadata;
// __mram_noinit len_t results[RESULT_CAPACITY];

BARRIER_INIT(barrier, NR_TASKLETS)

#define MASK_LOW32 0x1F /* 32 - 1 = 0x20 - 1 */
#define BIT_MASK 0x1
metadata_t meta;
len_t emb_size1;
volatile __mram_ptr void* dummy;

int main() {
    xoshiro128pp_state_t state;
    xoshiro128pp_t buffer[4];
    mram_itr_t itr1, itr2;
    uint32_t hamming_distance, seed, i, j, emb_size2;
    len_t mutated_idx, size1, size2, hamming_min;
    char *seq1, *seq2, c1, c2;

    if (!me()) {
        uint8_t i;
        mem_reset();
        // mram_read(&metadata, &meta, sizeof(metadata_t));
        // mram_read(&sizes[0], &size1, sizeof(size1));
        // emb_size1 = (size1 << 1) + size1; // the reference sequence is always the same
        dummy = bucket;
        dummy = sizes;
        // dummy = &metadata;
        // dummy = results;
    }
    // barrier_wait(&barrier);
    // mutated_idx = me();
    // while(mutated_idx < meta.size) {
    //     hamming_min = 0xFFFFFFFF;
    //     while(seed < meta.trials) {
    //         mram_itr_init(&itr1, (__mram_ptr void*)&bucket[0]);
    //         mram_itr_init(&itr2, (__mram_ptr void*)&bucket[mutated_idx]);
    //         {
    //             mram_read(&sizes[mutated_idx], &size2, sizeof(size2));
    //             emb_size2 = (size2 << 1) + size2; // FIXME copy sizes to wram
    //         }
    //         hamming_distance = 0;
    //         i = 0;
    //         c1 = c2 = 'N';
    //         xoshiro128pp_seed_state(&state, seed);
    //         while(c1 != '\0' || c2 != '\0') {
    //             if (!(i & MASK_LOW32)) {
    //                 #pragma unroll
    //                 for(j = 0; j < 4; ++j) buffer[j] = xoshiro128pp_next(&state); // get bitarray chunk 
    //             }

    //             c1 = (i < emb_size1 && mram_itr_cmp(&itr1, (__mram_ptr void*)(bucket + size1)              )) ? *(char*)mram_itr_deref(&itr1) : '\0';
    //             c2 = (i < emb_size2 && mram_itr_cmp(&itr2, (__mram_ptr void*)(&bucket[mutated_idx] + size2))) ? *(char*)mram_itr_deref(&itr2) : '\0';
    //             if (c1 != c2) ++(hamming_distance);

    //             if(buffer[(c1 >> 1) & 0x03] & BIT_MASK) mram_itr_advance(&itr1, 1, 1);
    //             if(buffer[(c2 >> 1) & 0x03] & BIT_MASK) mram_itr_advance(&itr2, 1, 1);

    //             #pragma unroll
    //             for(j = 0; j < 4; ++j) buffer[j] >>= 1;

    //             ++i;
    //         }
    //         if (hamming_min > hamming_distance) hamming_min = hamming_distance;  
    //     }
    //     mram_write(&hamming_min, &results[mutated_idx - 1], sizeof(hamming_min));
    //     mutated_idx += NR_TASKLETS;
    // }
    
    barrier_wait(&barrier);
    return 0;
}
