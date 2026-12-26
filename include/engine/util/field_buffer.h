#ifndef ENGINE_UTIL_FIELD_BUFFER_H
#define ENGINE_UTIL_FIELD_BUFFER_H

#include "common.h"

struct ItemMenuPart;

/* alloc_buffer_array.c */
void **alloc_buffer_array(void **buffers, s32 buffer_count);

/* realloc_field_buffer.c */
struct ItemMenuPart **rebuild_pointer_pool(void **buffer_slot, s32 entry_count, s32 clear_words);

#endif
