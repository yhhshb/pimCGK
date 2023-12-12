#include <time.h>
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
    int i, j;
    io_wrapper_t* data;
    io_slice_t* myslice;
    
    assert(blob);

    data = (io_wrapper_t*)blob;
    myslice = &data->v.slice[idx];

    for (i = 1; i < data->options.bucket_size; ++i) {
        shift = myslice->bucket.sizes[i - 1];
        if (!myslice->err) {
            myslice->err = compute_edit_distance(
                myslice->bucket.sequences.payload, 
                myslice->bucket.sizes[0], 
                myslice->bucket.sequences.payload + shift, 
                myslice->bucket.sizes[i], 
                &hdist
            );
        }
        if (hdist > LEN_MAX) myslice->err = OVERFLOW_ERROR;
        myslice->permutation[i - 1] = hdist; /* using permutation to save results, we will sort later */
    }
}

void cgk_cpu_exe(void* blob, long idx, int tid) {
    len_t shift, hdist, dmin, mlen;
    int i, j;
    io_wrapper_t* data;
    io_slice_t* myslice; 
    
    assert(blob);

    data = (io_wrapper_t*)blob;
    myslice = &data->v.slice[idx];

    for (i = 1; i < data->options.bucket_size; ++i) {
        shift = myslice->bucket.sizes[i - 1];
        mlen = myslice->bucket.sizes[i] - myslice->bucket.sizes[i-1];
        dmin = LEN_MAX;
        for (j = 0; j < data->options.embedding_trials; ++j) {
            if (!myslice->err) {
                myslice->err = cgk_3N_compare_fast( /* use the 3N version since its online implementation is faster */
                    myslice->bucket.sequences.payload, 
                    myslice->bucket.sizes[0], 
                    myslice->bucket.sequences.payload + shift, 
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

int benchmark_cpu(func_t builder, io_wrapper_t* wrap, len_t* index, clock_t* time) {
    clock_t start, stop;
    int err, i;

    assert(builder);
    assert(wrap);
    assert(index);
    assert(time);

    err = OK;
    start = clock();
    // no threadpool because input expected to be large and few threads == low overhead
    kt_for(wrap->options.nthreads, builder, (void*)wrap, wrap->options.n); 
    stop = clock();
    for (i = 0; i < wrap->options.n && !err; ++i) err = wrap->v.slice[i].err;
    *time = get_timediff(start, stop);
    return err;
}
