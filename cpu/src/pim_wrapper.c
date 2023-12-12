#include <assert.h>
#include <time.h>
#include <dpu.h>

#include "../include/pim_wrapper.h"
#include "../include/exceptions.h"
#include "../include/utils.h"

/*
This module
1) transfers buckets to DPUs
2) collect and combines results
*/

/*
Monolithic function dealing with DPU handling
*/
int benchmark_pim(func_t builder, size_t max_bucket_size, io_wrapper_t* wrap, len_t* index, clock_t* time) {
    clock_t start, stop;
    int err, i, j;
    io_wrapper_t* data;
    io_slice_t* myslice;
    len_t shift;
    len_t hdist;
    size_t chunk_size;
    struct dpu_set_t dpu_set, dpu_itr;
    uint32_t ndpus, dpu_idx;
    metadata_t meta;
    bool done, fault;

    assert(builder);
    assert(wrap);
    assert(index);
    assert(time);

    err = OK;
    data = (io_wrapper_t*)wrap;
    // myslice = &data->v.slice[idx];
    
    *time = 0;
    start = clock();
    DPU_ASSERT(dpu_alloc(data->options.ndpus, "backend=simulator", &dpu_set));
    DPU_ASSERT(dpu_load(dpu_set, data->options.dpu_binary, NULL));
    DPU_ASSERT(dpu_get_nr_dpus(dpu_set, &ndpus));
    fprintf(stderr, "Allocated %u DPU(s)\n", ndpus);
    assert(data->options.ndpus == ndpus);

    chunk_size = data->options.n / data->options.ndpus;
    chunk_size += data->options.n % data->options.ndpus != 0;
    for (i = 0; i < chunk_size; ++i) {// FIXME handle the case n < ndpus
        fprintf(stderr, "Loading data to DPUs...");
        // sending sequences...
        DPU_FOREACH(dpu_set, dpu_itr, dpu_idx) {
            DPU_ASSERT(dpu_prepare_xfer(dpu_itr, data->v.slice[i * chunk_size + dpu_idx].bucket.sequences.payload));
        }
        DPU_ASSERT(dpu_push_xfer(
            dpu_set,
            DPU_XFER_TO_DPU,
            "bucket",
            0,
            roundup(max_bucket_size, 8),
            DPU_XFER_ASYNC
        ));
        // DPU_ASSERT(dpu_sync(dpu_set));

        // sending sizes...
        DPU_FOREACH(dpu_set, dpu_itr, dpu_idx) {
            // for (j = 0; j < wrap->options.bucket_size; ++j) {
            //     fprintf(stderr, "sizes[%llu] = %llu\n", j, data->v.slice[i * chunk_size + dpu_idx].bucket.sizes[j]);
            // }
            DPU_ASSERT(dpu_prepare_xfer(dpu_itr, data->v.slice[i * chunk_size + dpu_idx].bucket.sizes));
        }
        DPU_ASSERT(dpu_push_xfer(
            dpu_set,
            DPU_XFER_TO_DPU,
            "cumulative_sizes",
            0,
            wrap->options.bucket_size * sizeof(len_t),
            DPU_XFER_ASYNC
        ));
        // DPU_ASSERT(dpu_sync(dpu_set));
        
        meta.size = data->options.bucket_size;
        meta.trials = data->options.embedding_trials;
        // sending metadata (sizes size = bucket size)...
        DPU_FOREACH(dpu_set, dpu_itr, dpu_idx) {
            DPU_ASSERT(dpu_prepare_xfer(dpu_itr, &meta));
        }
        DPU_ASSERT(dpu_push_xfer(
            dpu_set,
            DPU_XFER_TO_DPU,
            "metadata",
            0,
            sizeof(meta),
            DPU_XFER_ASYNC
        ));
        DPU_ASSERT(dpu_sync(dpu_set));
        fprintf(stderr, "DONE!\n");

        DPU_ASSERT(dpu_launch(dpu_set, DPU_ASYNCHRONOUS));

        // Do other stuff on the CPU..

        fprintf(stderr, "Waiting for DPU programs...");
        DPU_ASSERT(dpu_sync(dpu_set));
        DPU_ASSERT(dpu_status(dpu_set, &done, &fault));
        if (!done) {
            fprintf(stderr, "[Error] The DPUs are not done yet, yet we continued\n");
            return RUNTIME_ERROR;
        }
        if (fault) {
            fprintf(stderr, "[Error] One or more DPUs failed\n");
            return RUNTIME_ERROR;
        }
        fprintf(stderr, "DONE!\n");

        fprintf(stderr, "Retrieving results...");
        DPU_FOREACH(dpu_set, dpu_itr, dpu_idx) {
            DPU_ASSERT(dpu_prepare_xfer(dpu_itr, data->v.slice[i * chunk_size + dpu_idx].permutation));
        }
        DPU_ASSERT(dpu_push_xfer(
            dpu_set,
            DPU_XFER_FROM_DPU,
            "results",
            0,
            (data->options.bucket_size - 1) * sizeof(len_t),
            DPU_XFER_ASYNC
        ));
        DPU_ASSERT(dpu_sync(dpu_set));
        fprintf(stderr, "DONE!\n");
    }
    
    /* Logging */
    // DPU_FOREACH(dpu_set, dpu_itr) {
    //     dpu_log_read(dpu_itr, stderr);
    // }

    DPU_ASSERT(dpu_free(dpu_set));
    stop = clock();

    *time += get_timediff(start, stop);
    return err;
}

void cgk_pim_exe(void* blob, long idx, int tid) {
    // dummy function for API consistency
}
