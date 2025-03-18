#include "../../debug_option.h"
#define _POSIX_C_SOURCE 199309L
#include <time.h>
#undef _POSIX_C_SOURCE
#include <assert.h>
#include "../include/cpu_wrapper.h"
#include "../include/common.h"
#include "../include/exceptions.h"
#include "../include/edit_distance.h"
#include "../include/CGK.h"
#include "../include/utils.h"
#include "../../bundled/klib/include/kthread.h"

void ed_cpu_exe(void* blob, long idx, int tid) {
    len_t shift;
    diff_t hdist;
    size_t i;
    io_wrapper_t* data;
    io_bucket_t* myslice;
    
    assert(blob);

    data = (io_wrapper_t*)blob;
    assert(data);
    myslice = &data->v.buckets[idx];
    assert(myslice);
    assert(!myslice->err);
    assert(myslice->sequences);
    assert(myslice->sizes);
    assert(myslice->permutation);

    for (i = 1; i < data->options.bucket_size; ++i) {
        shift = myslice->sizes[i - 1];
        if (!myslice->err) {
            myslice->err = compute_edit_distance(
                myslice->sequences, 
                myslice->sizes[0], 
                myslice->sequences + shift, 
                myslice->sizes[i], 
                &hdist
            );
        }
        if (hdist > LEN_MAX) myslice->err = OVERFLOW_ERROR;
        myslice->permutation[i - 1] = hdist; /* using permutation to save results, we will sort later */
    }
}

void cgk_cpu_exe(void* blob, long idx, int tid) {
    len_t shift, dmin, mlen;
    size_t i, j, hdist;
    io_wrapper_t* data;
    io_bucket_t* myslice; 
    
    assert(blob);

    data = (io_wrapper_t*)blob;
    assert(data);
    myslice = &data->v.buckets[idx];
    assert(myslice);
    assert(!myslice->err);
    assert(myslice->sequences);
    assert(myslice->sizes);
    assert(myslice->permutation);

    for (i = 1; i < data->options.bucket_size && !myslice->err; ++i) {
        shift = myslice->sizes[i - 1];
        mlen = myslice->sizes[i] - myslice->sizes[i-1];
        dmin = LEN_MAX;
        for (j = 0; j < data->options.embedding_trials && !myslice->err; ++j) {
            if (!myslice->err) {
                myslice->err = cgk_3N_compare_fast( /* use the 3N version since its online implementation is faster */
                    myslice->sequences, 
                    myslice->sizes[0], 
                    myslice->sequences + shift, 
                    mlen, 
                    j, 
                    &hdist
                );
            }
            dmin = hdist < dmin ? hdist : dmin;
        }
        myslice->permutation[i - 1] = dmin; /* using permutation to save results, we will sort later */
    }
}

int benchmark_cpu(func_t builder, io_wrapper_t* wrap, size_t* time) {
    struct timespec start, stop;
    size_t i;
    int err;

    assert(builder);
    assert(wrap);
    assert(time);

    err = OK;
    if (!err) err = clock_gettime(CLOCK_MONOTONIC, &start);
    // no threadpool because input expected to be large and few threads == low overhead
    kt_for(wrap->options.nthreads, builder, (void*)wrap, wrap->options.n); 
    if (!err) err = clock_gettime(CLOCK_MONOTONIC, &stop);
    for (i = 0; i < wrap->options.n && !err; ++i) err = wrap->v.buckets[i].err;
    if (!err) *time = get_timediff(start, stop);
    else fprintf(stderr, "[CPU benchmark] error: %d\n", err);
    return err;
}
