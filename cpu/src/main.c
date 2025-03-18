#include "../../debug_option.h"
#include <stdio.h>
#include "../include/launcher.h"
#include "../include/tests.h"
#include "../include/exceptions.h"
#include "../../bundled/klib/include/ketopt.h"

void print_subcommand_help();

int main(int argc, char *argv[]) {
    ketopt_t om;
    int c;

    om = KETOPT_INIT;
    while ((c = ketopt(&om, argc, argv, 0, "h", NULL)) >= 0) {
        if (c == 'h') {
            fprintf(stderr, "Usage:\n");
            fprintf(stderr, "%s <subcommand> <options>", argv[0]);
            print_subcommand_help();
            return OK;
        }
    }

    if (om.ind == argc) {
        fprintf(stderr, "Subcommand not specified\n");
        print_subcommand_help();
        return ERROR;
    }

    if (strcmp(argv[om.ind], "benchmark") == 0) launch_benchmark_main(argc - om.ind, argv + om.ind);
    else if (strcmp(argv[om.ind], "tests") == 0) tests_main(argc - om.ind, argv + om.ind);
    else {
        fprintf(stderr, "Subcommand unrecognized\n");
        print_subcommand_help();
        return ERROR;
    }
    return OK;
}

void print_subcommand_help() {
    fprintf(stderr, "Subcommands:\n");
    fprintf(stderr, "\tbenchmark -- run benchmarks for CPU and PIM (true edit distance, cgk on CPU, cgk on PIM)\n");
    fprintf(stderr, "\ttests  -- run tests\n");
}
