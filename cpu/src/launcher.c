#include "../../debug_option.h"
#include <stdlib.h>
#include <stdio.h>
#include <assert.h>
#include "../include/launcher.h"
#include "../include/common.h"
#include "../include/exceptions.h"

#include "../include/cpu_wrapper.h"
#include "../include/pim_wrapper.h"

int launch_benchmark_main(int argc, char *argv[]) {
    io_wrapper_t wrap;
    len_t *index, *control_index;
    size_t measurements[ALGOSIZE];
    func_t algos[ALGOSIZE];
    size_t i, j, max_bucket_size;
    int err, check_result;

    assert(argv);

    algos[0] = ed_cpu_exe;
    algos[1] = cgk_cpu_exe;
    algos[2] = cgk_pim_exe;

    err = 0;
    index = NULL;
    control_index = NULL;
    for (i = 0; i < ALGOSIZE; ++i) measurements[i] = 0;
    if (!err) err = parse_options(argc, argv, &wrap.options);
    if (wrap.options.verbose > 0) print_options(stderr, &wrap.options);
    if (!err) err = io_init(&wrap.options, &wrap.v, &max_bucket_size);
    if (!err) index = (len_t*) malloc(wrap.options.n * (wrap.options.bucket_size - 1) * sizeof(len_t));
    if (!err && index == NULL) err = MALLOC_ERROR;
    for (i = wrap.options.algo_start; i < wrap.options.algo_end && !err; ++i) {
        if (algos[i]) {
            if (!err) {
                if (algos[i] == cgk_pim_exe) benchmark_pim(algos[i], max_bucket_size, &wrap, &measurements[i]);
                else err = benchmark_cpu(algos[i], &wrap, &measurements[i]);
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

    check_result = 1;
    if (!err && wrap.options.check) {
        int ok, outfiles;
        FILE *cpu_index, *dpu_index;
        size_t line_counter;

        ok = 1;
        cpu_index = dpu_index = NULL;
        if (wrap.options.verbose > 3) {
            cpu_index = fopen("cpu_index.txt", "w");
            dpu_index = fopen("dpu_index.txt", "w");
            if (cpu_index == NULL || dpu_index == NULL) {
                outfiles = RUNTIME_ERROR;
                fprintf(stderr, "Unable to open check files in writing\n");
            } else {
                outfiles = OK;
            }
        }
        max_bucket_size = wrap.options.bucket_size - 1; /*reusing variable for psize */
        for (i = 0; i < wrap.options.n; ++i) {
            if (wrap.options.verbose > 3 && outfiles == OK) {
                fprintf(cpu_index, "\nBucket [%lu] -----------------------------------------------------------", i);
                fprintf(dpu_index, "\nBucket [%lu] -----------------------------------------------------------", i);
            }
            for (j = 0; j < max_bucket_size; ++j) {
                size_t idx = i * max_bucket_size + j;
                if (index[idx] != control_index[idx]) ok = 0;

                if (wrap.options.verbose > 3 && outfiles == OK) {
                    fprintf(cpu_index, "%u\n", control_index[idx]);
                    fprintf(dpu_index, "%u\n", index[idx]);
                }
            }
            if (wrap.options.verbose > 3 && outfiles == OK) {
                fprintf(cpu_index, "-----------------------------------------------------------\n");
                fprintf(dpu_index, "-----------------------------------------------------------\n");
            }
        }
        if (ok) fprintf(stderr, "Everything is fine\n");
        else fprintf(stderr, "[FAIL] CPU results != DPU results\n");
        check_result = ok;
        if (wrap.options.verbose > 3 && outfiles == OK) {
            fclose(cpu_index);
            fclose(dpu_index);
        }
    }
    if (index) free(index);
    if (control_index) free(control_index);
    if (!err) io_destroy(&wrap.v);
    print_options_csv(stdout, &wrap.options);
    fprintf(stdout, ",%d,", check_result);
    for (i = wrap.options.algo_start; i < wrap.options.algo_end && !err; ++i) {
        fprintf(stdout, "%lu", measurements[i]);
        if (i != ALGOSIZE - 1) fprintf(stdout, ",");
    }
    fprintf(stdout, "\n");
    return err;
}
