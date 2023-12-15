#ifndef STRING_TYPES_H
#define STRING_TYPES_H

typedef unsigned long long len_t;
#define LEN_MAX 0xFFFFFFFF
typedef struct {
    char* payload;
    len_t size;
    len_t capacity;
} string_t;

#endif
