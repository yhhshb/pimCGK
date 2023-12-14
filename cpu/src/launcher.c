#include <stdlib.h>
#include <time.h>
#include <assert.h>
#include "../include/launcher.h"
#include "../include/common.h"
#include "../include/exceptions.h"

#include "../include/cpu_wrapper.h"
#include "../include/pim_wrapper.h"

#define ALGOSIZE 3

int launch_benchmark_main(int argc, char *argv[]) {
    io_wrapper_t wrap;
    len_t *index, *control_index;
    size_t max_bucket_size;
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
    control_index = NULL;
    for (i = 0; i < ALGOSIZE; ++i) {
        measurements[i] = 0;
    }
    if (!err) err = parse_options(argc, argv, &wrap.options);
    if (wrap.options.verbose > 0) print_options(stderr, &wrap.options);
    if (!err) err = io_init(&wrap.options, &wrap.v, &max_bucket_size);
    if (!err) index = (len_t*) malloc(wrap.options.n * (wrap.options.bucket_size - 1) * sizeof(len_t));
    if (!err && index == NULL) err = MALLOC_ERROR;
    for (i = 1; i < ALGOSIZE && !err; ++i) {
        if (algos[i]) {
            if (!err) {
                if (algos[i] == cgk_pim_exe) benchmark_pim(algos[i], max_bucket_size, &wrap, index, &measurements[i]);
                else err = benchmark_cpu(algos[i], &wrap, index, &measurements[i]);
            }
            if (!err) err = aggregate_results(&wrap.options, &wrap.v, index);
            if (!err && wrap.options.verbose > 3) err = print_aggregated_results(stderr, wrap.options.n, wrap.options.bucket_size, index);
            if (!err && wrap.options.check && algos[i] == cgk_cpu_exe) {
                control_index = index;
                index = (len_t*) malloc(wrap.options.n * (wrap.options.bucket_size - 1) * sizeof(len_t));
                if (index == NULL) err = MALLOC_ERROR;
            }
        }
    }
    if (!err && wrap.options.check) {
        int ok;
        // FILE *cpu_index, *dpu_index;

        // cpu_index = dpu_index = NULL;
        ok = 1;
        // cpu_index = fopen("cpu_index.txt", "w");
        // dpu_index = fopen("dpu_index.txt", "w");
        for (i = 0; i < wrap.options.n * (wrap.options.bucket_size - 1); ++i) {
            if (index[i] != control_index[i]) ok = 0;
            // fprintf(cpu_index, "%llu\n", control_index[i]);
            // fprintf(dpu_index, "%llu\n", index[i]);
        }
        if (ok) fprintf(stderr, "Everything is fine\n");
        else fprintf(stderr, "[FAIL] CPU results != DPU results\n");
        // fclose(cpu_index);
        // fclose(dpu_index);
    }
    if (index) free(index);
    if (control_index) free(control_index);
    if (!err) io_destroy(&wrap.v);
    print_options_csv(stdout, &wrap.options);
    fprintf(stdout, ",");
    for (i = 1; i < ALGOSIZE && !err; ++i) {
        fprintf(stdout, "%lu", measurements[i]);
        if (i == ALGOSIZE - 1) fprintf(stdout, "\n");
        else fprintf(stdout, ",");
    }
    return err;
}
