#ifndef STRING_TYPE_H
#define STRING_TYPE_H

typedef unsigned int len_t;
#define LEN_MAX 0xFFFFFFFF
typedef struct {
    char* payload;
    len_t size;
    len_t capacity;
} string_t;

int string_create(string_t* s, len_t l);
int string_destroy(string_t* s);
int string_reserve(string_t* s, len_t capacity);
int string_resize(string_t* s, len_t l);
int string_push_back(string_t* s, char c);
int string_concat(string_t* res, string_t* add);

#endif
