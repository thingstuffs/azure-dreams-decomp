#ifndef ENGINE_UTIL_FIELD_BUFFER_H
#define ENGINE_UTIL_FIELD_BUFFER_H

#include "common.h"

/* alloc_buffer_array.c */
s32 *alloc_buffer_array(s32 *buffers, s32 buffer_count);

/* realloc_field_buffer.c */
s32 *rebuild_pointer_pool(s32 *buffer_slot, s32 entry_count, s32 clear_words);

#endif
