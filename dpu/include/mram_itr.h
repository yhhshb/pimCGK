#ifndef MRAM_ITR_H
#define MRAM_ITR_H

#define MRAM_ITR_CACHE_SIZE 1024

typedef struct {
    unsigned char cache[MRAM_ITR_CACHE_SIZE];
    void *mram_index, *local_index;
} mram_itr_t
__attribute__((aligned(8)));

void itr_init(mram_itr_t* itr, void* mram_addr);
void* itr_deref(const mram_itr_t* itr);
void itr_advance(mram_itr_t* itr, unsigned int step, unsigned char elem_size);
bool itr_end(mram_itr_t* itr, unsigned int span);

#endif
