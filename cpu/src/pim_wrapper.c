#include <assert.h>
#include <time.h>
#include <dpu.h>

#include "../include/pim_wrapper.h"
#include "../include/exceptions.h"

/*
This module
1) transfers buckets to DPUs
2) collect and combines results
*/

int benchmark_pim(func_t builder, io_wrapper_t* wrap, len_t* index, clock_t* time) {
    clock_t start, stop;
    int err, i, j;
    io_wrapper_t* data;
    io_slice_t* myslice;
    len_t shift;
    len_t hdist;
    size_t chunk_size;
    struct dpu_set_t dpu_set, dpu_itr;
    uint32_t ndpus, dpu_idx;

    assert(builder);
    assert(wrap);
    assert(index);
    assert(time);

    err = OK;
    start = clock();

    data = (io_wrapper_t*)blob;
    myslice = &data->v.slice[idx];

    DPU_ASSERT(dpu_alloc(data->options.ndpus, NULL, &dpu_set));
    DPU_ASSERT(dpu_load(dpu_set, DPU_BINARY, NULL));
    DPU_ASSERT(dpu_get_nr_dpus(dpu_set, &ndpus));
    fprintf(stderr, "Allocated %u DPU(s)\n", ndpus);
    assert(data->options.ndpus == ndpus);

    chunk_size = data->options.n / data->options.ndpus + 1;
    for (i = 0; i < ; ++i) {// FIXME handle the case n < ndpus
        fprintf(stderr, "Loading data to DPUs\n");
        DPU_FOREACH(dpu_set, dpu_itr, dpu_idx) {
            DPU_ASSERT(dpu_prepare_xfer(dpu_itr, buckets[dpu_idx]));
        }
        DPU_ASSERT(dpu_push_xfer(
            dpu_set,
            DPU_XFER_TO_DPU,
            "bucket",
            0,
            BUCKET_SIZE,
            DPU_XFER_ASYNC
        ));
        DPU_ASSERT(dpu_sync(dpu_set));

        fprintf(stderr, "Running DPU programs\n");
        DPU_ASSERT(dpu_launch(dpu_set, DPU_ASYNCHRONOUS));

        // Do other stuff on the CPU..

        // FIXME how to sync with all DPUs?

        fprintf(stderr, "Retrieving results\n");
        DPU_FOREACH(dpu_set, dpu_itr, dpu_idx) {
            DPU_ASSERT(dpu_prepare_xfer(dpu_itr, results[dpu_idx]));
        }
        DPU_ASSERT(dpu_push_xfer(
            dpu_set,
            DPU_XFER_FROM_DPU,
            "results",
            0,
            RESULT_SIZE, // FIXME choose something to compute and modify accordingly
            DPU_XFER_ASYNC
        ));
        DPU_ASSERT(dpu_sync(dpu_set));
    }
    // for (i = 1; i < data->options.bucket_size; ++i) {
    //     shift = myslice->bucket.sizes[i - 1];
    //     if (!myslice->err) {
    //         myslice->err = compute_edit_distance(
    //             myslice->bucket.sequences.payload, 
    //             myslice->bucket.sizes[0], 
    //             myslice->bucket.sequences.payload + shift, 
    //             myslice->bucket.sizes[i], 
    //             &hdist
    //         );
    //     }
    //     myslice->permutation[i - 1] = hdist; /* using permutation to save results, we will sort later */
    // }
    DPU_ASSERT(dpu_free(dpu_set));

    *time = get_timediff(start, stop);
    return err;
}

void cgk_pim_exe(void* blob, long idx, int tid) {
    // dummy function for API consistency
}
