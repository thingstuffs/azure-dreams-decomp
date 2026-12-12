#include "common.h"
#include "m2c_compat.h"

#include "engine/cd.h"
#include "engine/graphics.h"
#include "engine/texture.h"

/* Reserve three slots for a sprite bundle after clearing marked entries. */
void load_three_slot_sprite_resource(s16 entity_id) {
    SpriteBundle *bundle;

    mark_sprite_resources_for_purge();
    clear_marked_slot_entries();
    bundle = prepare_uncached_sprite_resource(entity_id);
    if (bundle != 0) {
        drain_cd_command_queue();
        register_sprite_resource(entity_id, bundle);
    }
}
