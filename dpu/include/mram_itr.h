#ifndef MRAM_ITR_H
#define MRAM_ITR_H

#define MRAM_ITR_CACHE_SIZE 1024

typedef struct {
    unsigned char cache[MRAM_ITR_CACHE_SIZE];
    unsigned char *local_index;
    __mram_ptr void *mram_index;
} mram_itr_t
__attribute__((aligned(8)));

void mram_itr_init(mram_itr_t* itr, __mram_ptr void* mram_addr);
void* mram_itr_deref(const mram_itr_t* itr);
void mram_itr_advance(mram_itr_t* itr, unsigned int step, unsigned char elem_size);
int mram_itr_cmp(mram_itr_t* itr, __mram_ptr void* mram_end);

#endif
