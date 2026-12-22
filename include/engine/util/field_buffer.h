#ifndef ENGINE_UTIL_FIELD_BUFFER_H
#define ENGINE_UTIL_FIELD_BUFFER_H

#include "common.h"

struct ItemMenuPart;

/* alloc_buffer_array.c */
u16 **alloc_buffer_array(u16 **buffers, s32 buffer_count);

/* realloc_field_buffer.c */
struct ItemMenuPart **rebuild_pointer_pool(u16 **buffer_slot, s32 entry_count, s32 clear_words);

#endif
