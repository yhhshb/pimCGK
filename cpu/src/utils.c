#include "../../debug_option.h"
#include "../include/utils.h"

size_t absl(long long a) {
    return a >= 0 ? a : -a;
}

size_t get_timediff(struct timespec start, struct timespec stop) {
    return (stop.tv_sec - start.tv_sec) * 1000 + (stop.tv_nsec - start.tv_nsec) / 1000000L;
}

size_t roundup(size_t n, size_t unit)
{
    if (unit == 0) return n;
    unsigned long remainder = n % unit;
    if (remainder == 0) return n;
    return n + unit - remainder;
}
