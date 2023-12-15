#ifndef STRING_IMPL_H
#define STRING_IMPL_H

#include "../../string_types.h"

int string_create(string_t* s, len_t l);
int string_destroy(string_t* s);
int string_reserve(string_t* s, len_t capacity);
int string_resize(string_t* s, len_t l);
int string_push_back(string_t* s, char c);
int string_concat(string_t* res, string_t* add);

#endif
