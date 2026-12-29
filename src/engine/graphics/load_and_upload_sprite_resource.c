#include "common.h"
#include "engine/cd.h"
#include "engine/graphics.h"
#include "engine/texture.h"
#include "shared/monster_ids.h"

/* Load a sprite bundle, clearing marked slots first for the large Beldo. */
void load_and_upload_sprite_resource(s16 entity_type)
{
    SpriteBundle *bundle;

    if (entity_type == MONSTER_BELDO_LARGE) {
        mark_sprite_resources_for_purge();
        clear_marked_slot_entries();
    }
    bundle = prepare_uncached_sprite_resource(entity_type);
    if (bundle) {
        drain_cd_command_queue();
        if (entity_type == MONSTER_BELDO_LARGE) {
            register_and_upload_three_slot_sprite_resource(MONSTER_BELDO_LARGE, bundle);
        } else {
            register_and_upload_sprite_resource(entity_type, bundle);
        }
    }
}
