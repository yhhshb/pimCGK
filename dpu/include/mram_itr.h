#ifndef MRAM_ITR_H
#define MRAM_ITR_H

#include <mram.h>

#define MRAM_ITR_CACHE_SIZE 1024
#define TRANSFER_ALIGN_MASK 0x07

typedef struct {
    unsigned char cache[MRAM_ITR_CACHE_SIZE];
    unsigned char *local_index;
    __mram_ptr void *mram_index;
} mram_itr_t
__attribute__((aligned(8)));

static inline void mram_itr_init(mram_itr_t* itr, __mram_ptr void* mram_addr) {
    itr->local_index = itr->cache + ((uint32_t)mram_addr & TRANSFER_ALIGN_MASK);
    itr->mram_index = mram_addr;
    mram_read(itr->mram_index, itr->local_index, MRAM_ITR_CACHE_SIZE);
}

static inline void* mram_itr_deref(const mram_itr_t* itr) {
    return itr->local_index;
}

static inline void mram_itr_advance(mram_itr_t* itr, unsigned int byte_step) {
    itr->local_index += byte_step;
    itr->mram_index = (__mram_ptr unsigned char*)itr->mram_index + byte_step;
    if (itr->local_index >= (itr->cache + MRAM_ITR_CACHE_SIZE)) {
        mram_read(itr->mram_index, itr->cache, MRAM_ITR_CACHE_SIZE);
        // itr->local_index -= (int)(itr->cache + MRAM_ITR_CACHE_SIZE);
        itr->local_index = itr->cache + ((uint32_t)itr->mram_index & TRANSFER_ALIGN_MASK);
    }
}

static inline int mram_itr_cmp(mram_itr_t* itr, __mram_ptr void* mram_end) {
    return (__mram_ptr char*)itr->mram_index - (__mram_ptr char*)mram_end;
}

#endif
