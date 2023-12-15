#ifndef UTILS_H
#define UTILS_H

#include <time.h>

size_t absl(long long a);
size_t get_timediff(struct timespec start, struct timespec stop);
size_t roundup(size_t n, size_t unit);

#endif
