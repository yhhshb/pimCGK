#ifndef UTILS_H
#define UTILS_H

#define _POSIX_C_SOURCE 199309L
#include <time.h>
#undef _POSIX_C_SOURCE

size_t absl(long long a);
size_t get_timediff(struct timespec start, struct timespec stop);
size_t roundup(size_t n, size_t unit);

#endif
