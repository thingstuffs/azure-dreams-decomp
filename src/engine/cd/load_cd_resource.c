#include "engine/scene/address_slot.h"

#include "common.h"
#include "engine/texture/sprite_part_list.h"
#include "shared/sprite_frame_state.h"

/* Inferred present ownership; canonical row body is included unchanged. */
SpriteBundle *loaded_cd_resource_handle = NULL;

#include "engine/cd.h"

/*
 * Queues and drains the two CD resource descriptors, uploads the image to texture page 5 with its
 * palettes in the rows 510 and 508, and returns the address of loaded_cd_resource_handle.
 */
SpriteBundle **load_cd_resource(int resource_id) {
    queue_entity_resource_descriptor_pair(&cd_sprite_metadata_buffer, &cd_sprite_image_buffer, resource_id);
    drain_cd_command_queue();
    loaded_cd_resource_handle =
        upload_image_tiles(&cd_sprite_metadata_buffer, 5, CLUT_ID(0, 510), 0xF, &cd_sprite_image_buffer);
    return &loaded_cd_resource_handle;
}
