#ifndef EXCEPTIONS_H
#define EXCEPTIONS_H

typedef enum {
    OK = 0, 
    ERROR,
    RUNTIME_ERROR,
    LOGIC_ERROR,
    ARGUMENT_ERROR,
    PARSE_ERROR,
    MALLOC_ERROR,
    NULLPTR_ERROR,
    OVERFLOW_ERROR
} cgk_error_t;

#endif
