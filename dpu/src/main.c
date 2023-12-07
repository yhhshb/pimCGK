#include <stdbool.h>
#include <defs.h>
#include <alloc.h>
#include <barrier.h>

#include "../../common_types.h"
#include "../../bundled/xoshiro128++/include/xoshiro128++.h"
#include "../include/mram_itr.h"

#define SEQREAD_CACHE_SIZE 1024

__mram_noinit char bucket[BUCKET_CAPACITY];
__mram_noinit len_t sizes[BUCKET_SIZES_CAPACITY];
__mram_noinit metadata_t metadata;
__mram_noinit len_t results[RESULT_CAPACITY];

BARRIER_INIT(barrier, NR_TASKLETS)

#define MASK_LOW32 0x1F /* 32 - 1 = 0x20 - 1 */
#define BIT_MASK 0x1
metadata_t meta;
len_t emb_size1;

int main() {
    mram_itr_t itr1, itr2;
    xoshiro128pp_state_t state;
    xoshiro128pp_t buffer[4];
    uint32_t hamming_distance, seed, i, j, emb_size2;
    char *seq1, *seq2, c1, c2;
    len_t mutated_idx;

    if (!me()) {
        uint8_t i;
        mem_reset();
        mram_read(&metadata, &meta, sizeof(metadata_t));
        emb_size1 = (sizes[0] << 1) + sizes[0]; // the reference sequence is always the same
    }
    barrier_wait(&barrier);
    itr_init(&itr1, &bucket[0]);
    mutated_idx = me();

    while(mutated_idx < meta.size) {
        while(seed < meta.trials) {
            itr_init(&itr2, &bucket[mutated_idx]);
            emb_size2 = (sizes[mutated_idx] << 1) + sizes[mutated_idx]; // FIXME copy sizes to wram
            hamming_distance = 0;
            i = 0;
            c1 = c2 = 'N';
            xoshiro128pp_seed_state(&state, seed);
            while(c1 != '\0' || c2 != '\0') {
                if (!(i & MASK_LOW32)) {
                    #pragma unroll
                    for(j = 0; j < 4; ++j) buffer[j] = xoshiro128pp_next(&state); // get bitarray chunk 
                }

                c1 = (i < emb_size1 && itr_end(&itr1, sizes[0])) ? itr_deref(&itr1) : '\0';
                c2 = (i < emb_size2 && itr_end(&itr2, sizes[mutated_idx])) ? itr_deref(&itr2) : '\0';
                if (c1 != c2) ++(hamming_distance);

                if(buffer[(c1 >> 1) & 0x03] & BIT_MASK) itr_advance(&itr1, 1, 1);
                if(buffer[(c2 >> 1) & 0x03] & BIT_MASK) itr_advance(&itr2, 1, 1);

                #pragma unroll
                for(j = 0; j < 4; ++j) buffer[j] >>= 1;
                ++i;
            }
        }
        mutated_idx += NR_TASKLETS;
    }
    

    barrier_wait(&barrier);
    return 0;
}

// #define MASK_LOW32 0x1F /* 32 - 1 = 0x20 - 1 */
// #define BIT_MASK 0x1
// mram_read()
// /* Global variables common to all threads */
// metadata_t meta;
// len_t seq_idx, cumulative_length, emb_size1, emb_size2;
// seqreader_buffer_t seq1_cache, seq2_cache;
// seqreader_t sr1, sr2;
// bool next;
// char *seq1, *seq2;

// int old_main() {
//     xoshiro128pp_state_t state;
//     xoshiro128pp_t buffer[4];
//     len_t i, j, idx1, idx2, hamming_distance;
//     uint32_t seed;
//     char c1, c2;

//     if (!me()) {
//         mem_reset();
//         seq_idx = 0;
//         cumulative_length = 0;
//         // for (i = 0, j = 0; i < RESULT_CAPACITY; ++i, j += sizeof(cumulative_length)) {
//         //     mram_write(&cumulative_length, results[j], sizeof(cumulative_length));
//         // }
//         mram_read(&metadata, &meta, sizeof(metadata_t));
//         seq1_cache = seqread_alloc();
//         seq2_cache = seqread_alloc();
//         seq1 = seqread_init(seq1_cache, &bucket[seq_idx], &sr1); // init reference
//         cumulative_length += sizes[seq_idx];
//         emb_size1 = (sizes[seq_idx] << 1) + sizes[seq_idx];
//         ++seq_idx;
//         next = true;
//     }
//     barrier_wait(&barrier);

//     seed = me();
//     while(seq_idx < meta.size) {
//         if (!me()) { /*re-initialise sequences*/
//             seq1 = seqread_seek(&bucket[0], &sr1);
//             seq2 = seqread_init(seq2_cache, &bucket[cumulative_length], &sr2);
//             emb_size2 = (sizes[seq_idx] << 1) + seq_idx;
//         }

        
//     }
//     barrier_wait(&barrier);
//     return 0;
// }
