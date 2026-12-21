#include "common.h"

#include "engine/graphics.h"
#include "engine/town.h"

/* Runs the two Konami runtime routines in sequence. */
void init_town_runtime(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    load_town_sprite_bundle_and_clear_alternates();
    init_town_runtime_objects();
}
