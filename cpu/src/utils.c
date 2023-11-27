#include "../include/utils.h"

unsigned long absl(long a) {
    return a >= 0 ? a : -a;
}

clock_t get_timediff(clock_t start, clock_t stop) {
    return stop - start;
}
