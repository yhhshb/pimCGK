#include <defs.h>
#include <alloc.h>
#include <barrier.h>

#include "../../common_types.h"
#include "../include/CGK_light.h"

__mram_noinit char bucket[BUCKET_CAPACITY];
__mram_noinit len_t sizes[BUCKET_SIZES_CAPACITY];
__mram_noinit len_t size[1];
__mram_noinit len_t results[RESULT_CAPACITY];

BARRIER_INIT(barrier, NR_TASKLETS)

int main() {
    int i;
    volatile len_t dummy;

    if (!me()) mem_reset();
    barrier_wait(&barrier);

    // for each pair (original, mutated)
    //   each tasklet has to:
    //   1) choose a seed
    //   2) run CGK for given seed on (original, mutated)
    //   3) update global min of that pair

    dummy = bucket[0];
    dummy = sizes[0];
    dummy = size[0];
    dummy = results[0];

    barrier_wait(&barrier);
    return 0;
}
