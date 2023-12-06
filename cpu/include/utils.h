#ifndef UTILS_H
#define UTILS_H

#include <time.h>

size_t absl(long long a);
clock_t get_timediff(clock_t start, clock_t stop);
size_t roundup(size_t n, size_t unit);

#endif
