#ifndef EDIT_DISTANCE_H
#define EDIT_DISTANCE_H

#include <stddef.h>

typedef size_t diff_t;

int compute_edit_distance(char* str1, size_t l1, char* str2, size_t l2, diff_t* distance);

#endif
