#include "common.h"
#include "engine/cd.h"
#include "engine/graphics.h"
#include "engine/texture.h"

/* Load a sprite bundle, clearing marked slots first for type 0x38. */
void load_and_upload_sprite_resource(s16 entity_type)
{
    SpriteBundle *bundle;

    if (entity_type == 0x38) {
        mark_sprite_resources_for_purge();
        clear_marked_slot_entries();
    }
    bundle = prepare_uncached_sprite_resource(entity_type);
    if (bundle) {
        drain_cd_command_queue();
        if (entity_type == 0x38) {
            register_sprite_resource(0x38, bundle);
        } else {
            register_and_upload_sprite_resource(entity_type, bundle);
        }
    }
}
