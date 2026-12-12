#include "common.h"
#include "town/scene.h"
extern u32 scene_eight_byte_table_index, scene_eight_byte_table_base;
/* Replaces D_80700A3C with its previous value times eight plus D_807013AC. */
void advance_table_index_by_eight_byte_stride(void) { u32 *index = &scene_eight_byte_table_index; *index = (*index << 3) + scene_eight_byte_table_base; }
