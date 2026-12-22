#include "common.h"
#include "town/scene.h"
#include "town/scene/flag_list.h"
/* Replaces scene_packed_index with its previous value times eight plus scene_packed_index_offset. */
void shift_index_and_add_offset(void) { u32 *index = &scene_packed_index; *index = (*index << 3) + scene_packed_index_offset; }
