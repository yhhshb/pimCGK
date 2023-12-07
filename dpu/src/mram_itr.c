#include <mram.h>
#include "../include/mram_itr.h"

void itr_init(mram_itr_t* itr, void* mram_addr) {
    itr->index = &cache[0];
    itr->start = mram_addr;
    mram_read(mram_addr, cache, MRAM_ITR_CACHE_SIZE);
}

void* itr_deref(const mram_itr_t* itr) {
    return itr->index;
}

void itr_advance(mram_itr_t* itr, unsigned int step, unsigned char elem_size) {
    unsigned int inc = step*elem_size;
    itr->index += inc;
    itr->start += inc;
    if (itr->index >= (cache + MRAM_ITR_CACHE_SIZE)) {
        mram_read(itr->start, cache, MRAM_ITR_CACHE_SIZE);
        itr->index -= (cache + MRAM_ITR_CACHE_SIZE);
    }
}

int itr_is_end(mram_itr_t* itr, void* mram_end) {
    if (itr->mram_index == mram_end) return 1;
    else if (itr->mram_index > mram_end) return -1;
    else return 0;
}