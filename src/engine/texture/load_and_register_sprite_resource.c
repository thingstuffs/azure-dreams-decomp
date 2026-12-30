#include "common.h"

#include "engine/cd.h"
#include "engine/graphics.h"
#include "engine/texture.h"

/* Frees all loaded sprite resources, then loads and registers the sprite resource of an id. */
void load_and_register_sprite_resource(s16 entity_id) {
    SpriteBundle *bundle;

    mark_sprite_resources_for_purge();
    clear_marked_slot_entries();
    bundle = prepare_uncached_sprite_resource(entity_id);
    if (bundle != NULL) {
        drain_cd_command_queue();
        register_and_upload_three_slot_sprite_resource(entity_id, bundle);
    }
}
