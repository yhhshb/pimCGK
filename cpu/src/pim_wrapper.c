#define _POSIX_C_SOURCE 199309L
#include <time.h>
#undef _POSIX_C_SOURCE
#include <dpu.h>
#include <assert.h>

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
int benchmark_pim(func_t builder, size_t max_bucket_size, io_wrapper_t* wrap, len_t* index, size_t* time) {
    struct timespec start, stop;
    int err, i, j;
    io_wrapper_t* data;
    len_t shift;
    len_t hdist;
    size_t nchunks;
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
    
    *time = 0;
    if (!err) err = clock_gettime(CLOCK_MONOTONIC, &start);

    meta.size = data->options.bucket_size;
    meta.trials = data->options.embedding_trials;
    nchunks = data->options.n / data->options.ndpus + (data->options.n % data->options.ndpus != 0);
    
    for (i = 0; i < nchunks; ++i) {
        uint32_t dpus_to_alloc = data->options.n - i * data->options.ndpus;
        dpus_to_alloc = dpus_to_alloc >= data->options.ndpus ? data->options.ndpus : dpus_to_alloc;
        DPU_ASSERT(dpu_alloc(dpus_to_alloc, NULL, &dpu_set)); // "backend=simulator" instead of NULL for explicit simulator use
        DPU_ASSERT(dpu_load(dpu_set, data->options.dpu_binary, NULL));
        DPU_ASSERT(dpu_get_nr_dpus(dpu_set, &ndpus));
        if (wrap->options.verbose > 0) fprintf(stderr, "Allocated %u DPU(s)\n", ndpus);
        if (ndpus != dpus_to_alloc) {
            fprintf(stderr, "number of allocated DPUs different than requested");
        }

        if (wrap->options.verbose > 0) fprintf(stderr, "Loading data to DPUs...\n");
        if (wrap->options.verbose > 1) fprintf(stderr, "\tSending sequences...");
        DPU_FOREACH(dpu_set, dpu_itr, dpu_idx) {
            DPU_ASSERT(dpu_prepare_xfer(dpu_itr, data->v.buckets[i * wrap->options.ndpus + dpu_idx].sequences));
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

        if (wrap->options.verbose > 1) fprintf(stderr, "DONE\n\tSending sizes...");
        DPU_FOREACH(dpu_set, dpu_itr, dpu_idx) {
            // for (j = 0; j < wrap->options.bucket_size; ++j) {
            //     fprintf(stderr, "sizes[%llu] = %llu\n", j, data->v.buckets[i * wrap->options.ndpus + dpu_idx].sizes[j]);
            // }
            DPU_ASSERT(dpu_prepare_xfer(dpu_itr, data->v.buckets[i * wrap->options.ndpus + dpu_idx].sizes));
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
        
        // sending metadata (sizes size = bucket size)...
        if (wrap->options.verbose > 1) fprintf(stderr, "DONE\n\tSending metadata...");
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
        // DPU_ASSERT(dpu_sync(dpu_set));
        if (wrap->options.verbose > 1) fprintf(stderr, "DONE\n");
        if (wrap->options.verbose > 0) fprintf(stderr, "DONE!\n");

        if (wrap->options.verbose > 0) fprintf(stderr, "Run DPUs\n");
        DPU_ASSERT(dpu_launch(dpu_set, DPU_ASYNCHRONOUS));
        // Do other stuff on the CPU..

        if (wrap->options.verbose > 0) fprintf(stderr, "Waiting for DPU programs...");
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
        if (wrap->options.verbose > 0)  fprintf(stderr, "DONE!\n");

        if (wrap->options.verbose > 0) fprintf(stderr, "Retrieving results...");
        DPU_FOREACH(dpu_set, dpu_itr, dpu_idx) {
            DPU_ASSERT(dpu_prepare_xfer(dpu_itr, data->v.buckets[i * wrap->options.ndpus + dpu_idx].permutation));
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
        if (wrap->options.verbose > 0) fprintf(stderr, "DONE!\n");

        /* Logging */
        if (wrap->options.verbose > 2) {
            DPU_FOREACH(dpu_set, dpu_itr) {
                dpu_log_read(dpu_itr, stderr);
            }
        }

        DPU_ASSERT(dpu_free(dpu_set));
    }
    
    if (!err) err = clock_gettime(CLOCK_MONOTONIC, &stop);
    if (!err) *time += get_timediff(start, stop);
    else fprintf(stderr, "Error when computing elapsed time\n");

    return err;
}

void cgk_pim_exe(void* blob, long idx, int tid) {
    // dummy function for API consistency
}
