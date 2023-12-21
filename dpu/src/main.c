#include <stdbool.h>
#include <defs.h>
#include <alloc.h>
#include <barrier.h>
#include <mram.h>

#include "../../common_types.h"
#include "../../bundled/xoshiro128++/include/xoshiro128++.h"
#include "../include/mram_itr.h"

// #include <stdio.h>
// #include <mutex.h>

__mram_noinit char bucket[BUCKET_CAPACITY];
__mram_noinit len_t cumulative_sizes[BUCKET_SIZES_CAPACITY];
__mram_noinit metadata_t metadata;
__mram_noinit uint64_t results[RESULT_CAPACITY];

BARRIER_INIT(barrier, NR_TASKLETS)
// MUTEX_INIT(pmut);

#define MASK_LOW32 0x1F /* 32 - 1 = 0x20 - 1 */
#define BIT_MASK 0x1
__attribute__((aligned(64))) metadata_t meta;
len_t size1, emb_size1;

// static inline void print_buffer(void* buffer, uint32_t len) {
//     uint32_t i;
//     for (i = 0; i < len; ++i) {
//         printf("%c", ((char*)buffer)[i]);
//     }
// }

int main() {
    xoshiro128pp_state_t state;
    xoshiro128pp_t buffer[4];
    mram_itr_t itr1, itr2;
    len_t mutated_idx, size2[4], emb_size2, hamming_min;
    uint64_t transfer_buffer;
    uint32_t hamming_distance, seed, i, j;
    char *seq1, *seq2, c1, c2;

    if (!me()) {
        mem_reset();
        mram_read(&metadata, &meta, sizeof(metadata_t));
        mram_read(&cumulative_sizes[0], &transfer_buffer, sizeof(transfer_buffer));
        size1 = ((len_t*)(&transfer_buffer))[0];
        emb_size1 = (size1 << 1) + size1; // the reference sequence is always the same
        // mutex_lock(pmut); {
        //     printf("[Thread %u] bucket size = %u\n", me(), meta.size);
        //     printf("size1 = %u\n", size1);
        //     for (i = 0; i < meta.size; ++i) printf("sizes[%u] = %u\n", i, cumulative_sizes[i]);
        // } mutex_unlock(pmut);
    }
    barrier_wait(&barrier);

    mutated_idx = me(); // avoid bucket[0] vs bucket[0] comparisons
    while((mutated_idx + 1) < meta.size) {
        seed = 0;
        hamming_min = 0xFFFFFFFF;
        mram_read(&cumulative_sizes[mutated_idx], size2, sizeof(len_t) << 2); // load mutated sequence length in wram
        size2[0] = size2[mutated_idx & 0x01]; // taking care of 8 Byte-aligned transfers
        size2[1] = size2[1 + (mutated_idx & 0x01)];
        size2[0] = size2[1] - size2[0]; // actual size is stored in size2[0]
        emb_size2 = (size2[0] << 1) + size2[0]; // compute embedding length for mutated sequence
        itr1.mram_index = itr2.mram_index = NULL;
        while(seed < meta.trials) {
            mram_itr_init(&itr1, (__mram_ptr void*)&bucket[0]);
            mram_itr_init(&itr2, (__mram_ptr void*)&bucket[size2[1] - size2[0]]); // get stating position of mutated sequence
            // mutex_lock(pmut); {
            //     printf("[Thread %d]\n", me());
            //     printf("size1 = %u\nsize2[0] = %u\nsize2[1] = %u\nemb_size1 = %u\nemb_size2 = %u\n", 
            //         size1, 
            //         size2[0], 
            //         size2[1], 
            //         emb_size1, 
            //         emb_size2
            //     );
            //     printf("itr1:\n");
            //     print_buffer(itr1.cache, MRAM_ITR_CACHE_SIZE);
            //     printf("\n");
            //     printf("cache shift = %d\n", itr1.local_index - itr1.cache);
            //     printf("itr2:\n");
            //     print_buffer(itr2.cache, MRAM_ITR_CACHE_SIZE);
            //     printf("\n");
            //     printf("cache shift = %d\n", itr2.local_index - itr2.cache);
            //     printf("bucket shift = %u\n", size2[1] - size2[0]);
            // } mutex_unlock(pmut);

            hamming_distance = 0;
            i = 0;
            c1 = c2 = 'N';
            xoshiro128pp_seed_state(&state, seed);

            while(c1 != '\0' || c2 != '\0') {
                if (!(i & MASK_LOW32)) {
                    #pragma unroll
                    for(j = 0; j < 4; ++j) buffer[j] = xoshiro128pp_next(&state); // get bitarray chunk 
                }

                c1 = (i < emb_size1 && mram_itr_cmp(&itr1, (__mram_ptr void*)(bucket + size1)   ) < 0) ? *(char*)mram_itr_deref(&itr1) : '\0';
                c2 = (i < emb_size2 && mram_itr_cmp(&itr2, (__mram_ptr void*)(&bucket[size2[1]])) < 0) ? *(char*)mram_itr_deref(&itr2) : '\0';
                // mutex_lock(pmut);
                // printf("[Thread %d] %d != %d\n", me(), c1, c2);
                // mutex_unlock(pmut);
                if (c1 != c2) ++(hamming_distance);

                if(buffer[(c1 >> 1) & 0x03] & BIT_MASK) mram_itr_advance(&itr1, 1);
                if(buffer[(c2 >> 1) & 0x03] & BIT_MASK) mram_itr_advance(&itr2, 1);

                #pragma unroll
                for(j = 0; j < 4; ++j) buffer[j] >>= 1;

                ++i;
            }

            // mutex_lock(pmut);
            // printf("[Thread %d] hamming_min = %u, distance = %u\n", me(), hamming_min, hamming_distance);
            // mutex_unlock(pmut);

            if (hamming_min > hamming_distance) hamming_min = hamming_distance;
            ++seed;
        }
        // mutex_lock(pmut);
        // printf("[Thread %d] hamming_min = %u\n", me(), hamming_min);
        // mutex_unlock(pmut);

        transfer_buffer = hamming_min;
        mram_write(&transfer_buffer, &results[mutated_idx], sizeof(transfer_buffer)); // No race conditions since each tasklet handles one single pair of sequences
        mutated_idx += NR_TASKLETS;
    }

    barrier_wait(&barrier);
    return 0;
}
