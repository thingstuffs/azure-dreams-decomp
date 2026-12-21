#include "common.h"

#include "engine/graphics.h"
#include "engine/town.h"
#include "town/map/resource.h"

/* Run the runtime sequence ending in town_seq_reserve(0x2B, 0x200). */
void init_town_runtime_with_sequence(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    load_town_sprite_bundle_and_clear_alternates();
    init_town_runtime_objects();
    town_seq_reserve(0x2B, 0x200);
}
