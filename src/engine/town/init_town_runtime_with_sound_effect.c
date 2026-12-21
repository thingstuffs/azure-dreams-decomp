#include "common.h"

#include "engine/graphics.h"
#include "engine/town.h"
#include "town/map/resource.h"


/* Invoke operation 0xD with -1, then run the two runtime routines. */
void init_town_runtime_with_sound_effect(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    town_se_reserve(0xD, -1);
    load_town_sprite_bundle_and_clear_alternates();
    init_town_runtime_objects();
}
