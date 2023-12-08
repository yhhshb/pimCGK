#include <mram.h>
#include "../include/mram_itr.h"

void mram_itr_init(mram_itr_t* itr, __mram_ptr void* mram_addr) {
    itr->local_index = itr->cache;
    itr->mram_index = mram_addr;
    mram_read(mram_addr, itr->cache, MRAM_ITR_CACHE_SIZE);
}

void* mram_itr_deref(const mram_itr_t* itr) {
    return itr->local_index;
}

void mram_itr_advance(mram_itr_t* itr, unsigned int step, unsigned char elem_size) {
    unsigned int inc = step*elem_size;
    itr->local_index += inc;
    itr->mram_index = (__mram_ptr unsigned char*)itr->mram_index + inc;
    if (itr->local_index >= (itr->cache + MRAM_ITR_CACHE_SIZE)) {
        mram_read(itr->mram_index, itr->cache, MRAM_ITR_CACHE_SIZE);
        itr->local_index -= (int)(itr->cache + MRAM_ITR_CACHE_SIZE);
    }
}

int mram_itr_cmp(mram_itr_t* itr, __mram_ptr void* mram_end) {
    if (itr->mram_index == mram_end) return 1;
    else if (itr->mram_index > mram_end) return -1;
    else return 0;
}
