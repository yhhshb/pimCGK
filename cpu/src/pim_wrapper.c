#include <assert.h>
#include "../include/pim_wrapper.h"
#include "../include/common.h"
#include "../include/exceptions.h"

/*
This module
1) transfers buckets to DPUs
2) collect and combines results
*/

void cgk_pim_exe(void* blob, long idx, int tid) {
    len_t shift; 
    len_t hdist;
    int i, j;
    io_wrapper_t* data;
    io_slice_t* myslice;
    
    assert(blob);

    data = (io_wrapper_t*)blob;
    myslice = &data->v.slice[idx];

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
}
