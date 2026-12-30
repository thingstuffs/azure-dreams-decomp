#include "common.h"
#include "engine/cd.h"
#include "engine/scene.h"
#include "slus.h"

#include "town/shop/object.h"
#include "slus/display_resource_cache_keys_data.h"

/* Invalidate the monster status cache by setting the even entries of the eight halfwords to -1. */
void invalidate_monster_status_cache(void) {
    display_resource_cache_keys[STATUS_KEY_SPECIES] = -1;
    display_resource_cache_keys[2] = -1;
    display_resource_cache_keys[4] = -1;
    display_resource_cache_keys[6] = -1;
}

/* Forwards five arguments to create_monster_status_object after calling load_bin_nametwin and drain_cd_command_queue; returns the opened display object. */
ObjectNodeHeader *load_and_open_monster_status_display(struct ActorRecord *actor, s32 slot_index, s32 x, s32 y, s32 z) {
    load_bin_nametwin();
    drain_cd_command_queue();
    return create_monster_status_object(actor, slot_index, x, y, z);
}
