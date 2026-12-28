#ifndef ENGINE_RESOURCE_TYPE_LIST_LAYOUTS_DATA_H
#define ENGINE_RESOURCE_TYPE_LIST_LAYOUTS_DATA_H

#include "common.h"

#include "engine/scene/command_words.h"

/* How the geometry of one map kind is loaded and laid out: the disc command, the number of packed chunks, the
 * number of face lists, and where the parts begin, in words from the start of the unpacked block. */
typedef struct ResourceTypeListLayout {
    CdReadCommand *read_command;
    u16 packed_chunk_count;
    u16 face_list_count; /* their addresses are relative to the block until relocate_resource_type_lists adds it */
    u16 cell_faces_word; /* the four offsets lead to the members of MapGrid with the same names */
    u16 vertices_word;
    u16 surface_planes_word;
    u16 tile_kind_flags_word;
} ResourceTypeListLayout;

extern ResourceTypeListLayout *resource_type_list_layouts[];

#endif
