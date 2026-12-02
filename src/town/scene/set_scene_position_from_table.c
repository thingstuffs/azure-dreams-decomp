#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "m2c_compat.h"
#include "town/scene/fixed_position.h"
#include "town/scene.h"



extern s16 scene_indexed_position_triples[];


/* Pass the callback-selected eight-byte table entry to set_scene_position_triple. */
void set_scene_position_from_table(void) {
    set_scene_position_triple((town_scene_root->services->callback_2D4(0) * 4) + scene_indexed_position_triples);
}
