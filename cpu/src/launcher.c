#include <stdlib.h>
#include <time.h>
#include <assert.h>
#include "../include/launcher.h"
#include "../include/common.h"
#include "../include/exceptions.h"
#include "../include/utils.h"
#include "../../bundled/klib/include/kthread.h"

#include "../include/cpu_wrapper.h"
#include "../include/pim_wrapper.h"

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

#define ALGOSIZE 2

int launch_benchmark_main(int argc, char *argv[]) {
    io_wrapper_t wrap;
    len_t* index;
    clock_t measurements[ALGOSIZE];
    func_t algos[ALGOSIZE];
    // void* pool;
    int err, i;

    assert(argv);

    algos[0] = ed_cpu_exe;
    algos[1] = cgk_cpu_exe;
    algos[2] = cgk_pim_exe;

    err = 0;
    index = NULL;
    // pool = NULL;
    if (!err) err = parse_options(argc, argv, &wrap.options);
    if (wrap.options.verbose > 1) print_options(stderr, &wrap.options);
    if (!err) err = io_init(&wrap.options, &wrap.v);
    if (!err) index = (len_t*) malloc(wrap.options.n * (wrap.options.bucket_size - 1) * sizeof(len_t));
    if (!err && index == NULL) err = MALLOC_ERROR;
    // if (!err) {
    //     pool = kt_forpool_init(wrap.options.nthreads);
    //     if (!pool) err = MALLOC_ERROR;
    // }
    for (i = 0; i < ALGOSIZE && !err; ++i) {
        measurements[i] = 0;
        if (algos[i]) {
            if (!err) {
                if (algos[i] == cgk_pim_exe) benchmark_pim(algos[i], &wrap, index, &measurements[i]);
                else err = benchmark_cpu(algos[i], &wrap, index, &measurements[i]);
            }
            if (!err) err = aggregate_results(&wrap.options, &wrap.v, index);
            if (!err) err = print_aggregated_results(stderr, wrap.options.n, wrap.options.bucket_size, index);
        }
    }
    // if (pool) kt_forpool_destroy(pool);
    if (index) free(index);
    io_destroy(&wrap.v);
    for (i = 0; i < ALGOSIZE && !err; ++i) {
        fprintf(stdout, "%lu", measurements[i]);
        if (i == ALGOSIZE - 1) fprintf(stdout, "\n");
        else fprintf(stdout, ",");
    }
    return err;
}
