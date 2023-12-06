#include "../include/utils.h"

size_t absl(long long a) {
    return a >= 0 ? a : -a;
}

clock_t get_timediff(clock_t start, clock_t stop) {
    return stop - start;
}

size_t roundup(size_t n, size_t unit)
{
    if (unit == 0) return n;
    unsigned long remainder = n % unit;
    if (remainder == 0) return n;
    return n + unit - remainder;
}
