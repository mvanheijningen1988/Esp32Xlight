#pragma once
#include <stdlib.h>
#define MALLOC_CAP_INTERNAL 1
#define MALLOC_CAP_8BIT 2
inline void* heap_caps_calloc(size_t count, size_t size, int) { return calloc(count, size); }
inline void heap_caps_free(void* value) { free(value); }
