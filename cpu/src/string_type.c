#include <assert.h>
#include <stddef.h>
#include <stdlib.h>
// #include <stdio.h>
#include <string.h>
#include "../include/string_type.h"
#include "../include/exceptions.h"

int string_create(string_t* s, len_t l) {
    assert(s);
    s->capacity = l ? l : 1;
    s->payload = (char*) malloc(s->capacity);
    if (s->payload == NULL) return MALLOC_ERROR;
    s->size = l;
    return OK;
}

int string_destroy(string_t* s) {
    assert(s);
    if (s->payload != NULL) free(s->payload);
    s->payload = NULL;
    s->size = 0;
    s->capacity = 0;
    return OK;
}

int string_reserve(string_t* s, len_t capacity) {
    assert(s);
    s->payload = (char*) realloc(s->payload, capacity);
    if (s->payload == NULL) return MALLOC_ERROR;
    s->capacity = capacity;
    return OK;
}

int string_resize(string_t* s, len_t l) {
    int i, err;
    assert(s);
    err = OK;
    if (l <= s->capacity) {
        //if (l > s->size) for(i = s->size; i < s->capacity; ++i) s->payload[i] = '\0';
        s->size = l;
    } else {
        if (!err) err = string_reserve(s, l);
        if (!err) err = string_resize(s, l);
    }
    return err;
}

int string_push_back(string_t* s, char c) {
    int err;
    assert(s);
    err = OK;
    if (s->size == s->capacity)  if (!err) err = string_reserve(s, 2 * s->capacity);
    if (!err) s->payload[s->size++] = c;
    return err;
}

int string_concat(string_t* res, string_t* add) {
    len_t old_size;
    void* erraddr;
    assert(res);
    assert(add);
    old_size = res->size;
    string_resize(res, old_size + add->size);
    erraddr = NULL;
    erraddr = memcpy(&res->payload[old_size], add->payload, add->size);
    if (erraddr == NULL) return MALLOC_ERROR;
    return OK;
}
