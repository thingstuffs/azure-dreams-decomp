#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/fixed_position.h"
#include "town/scene.h"



#include "town/data.h"


/* Apply the selected position triple and return its final component to the script. */
s32 set_scene_position_from_table(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    return set_scene_position_triple((town_scene_root->services->get_player_homerank(0) * 4) + scene_indexed_position_triples);
}
