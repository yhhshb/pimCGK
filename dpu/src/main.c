#include <defs.h>
#include <alloc.h>
#include <seqread.h>
#include <barrier.h>

#include "../../common.h"

__mram_noinit char bucket[BUCKET_SIZE];
__mram_noinit char results[RESULT_SIZE];

BARRIER_INIT(barrier, NR_TASKLETS)

int main() {
    int i;
    if (!me()) mem_reset();
    barrier_wait(&barrier);

    barrier_wait(&barrier);
    return 0;
}
