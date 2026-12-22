#ifndef ENGINE_RESOURCE_TYPE_LIST_LAYOUTS_DATA_H
#define ENGINE_RESOURCE_TYPE_LIST_LAYOUTS_DATA_H

#include "common.h"

#include "engine/scene/cd_read_request.h"

/* The loader uses the data pointer and count at +0 and +4. Adjusting the list's pointers after loading uses
 * the second count at +6 and four offsets, counted in words, at +8 through +E. */
typedef struct ResourceTypeListLayout {
    ResourceChunkRequest *data;
    u16 packed_chunk_count;
    u16 relocation_count;
    u16 off8;
    u16 offA;
    u16 offC;
    u16 offE;
} ResourceTypeListLayout;

extern ResourceTypeListLayout *resource_type_list_layouts[];

#endif
