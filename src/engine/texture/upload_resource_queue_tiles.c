/* Texture resource loading, image-tile uploads and sprite metadata pointer fix-up. */
#include "engine/resource/resource_queue_input_buffer.h"
#include "engine/cd.h"
#include "engine/resource.h"
#include "engine/texture.h"

/* The sprite bundle of the last resource loaded through the fixed buffers. */
static SpriteBundle *runtime_texture_resource_handle = NULL;

/* The fixed resource queue uploads its sheet on the page used by flagged parts. */
#define QUEUE_OTHER_PAGE_OFFSET 0xB /* Offset parts with SPRITE_PART_OTHER_PAGE by the uploaded sheet page */

/* Loads paired resource buffers from CD, uploads their image tiles, and returns the texture-handle slot. */
SpriteBundle **load_and_publish_texture_resource_pair(int resource_id) {
    queue_entity_resource_descriptor_pair(&resource_queue_input_buffer, &resource_queue_image_buffer, resource_id);
    drain_cd_command_queue();
    runtime_texture_resource_handle =
        upload_image_tiles(&resource_queue_input_buffer, QUEUE_OTHER_PAGE_OFFSET, CLUT_ID(0, 484),
                           SPRITE_DEFAULT_PAGE_OFFSET, &resource_queue_image_buffer);
    return &runtime_texture_resource_handle;
}

/* Queues the resource's two reads into the fixed buffers and returns the texture-handle slot. */
SpriteBundle **queue_cd_resource(s32 id) {
    queue_entity_resource_descriptor_pair(&resource_queue_input_buffer, &resource_queue_image_buffer, id);
    return &runtime_texture_resource_handle;
}

/* Uploads image tiles from the fixed resource buffers and publishes the texture handle. */
void upload_resource_queue_tiles(u32 unused_state) {
    runtime_texture_resource_handle =
        upload_image_tiles(&resource_queue_input_buffer, QUEUE_OTHER_PAGE_OFFSET, CLUT_ID(0, 484),
                           SPRITE_DEFAULT_PAGE_OFFSET, &resource_queue_image_buffer);
}

/* Relocates sprite metadata, patches texture and palette IDs, and publishes the fixed resource buffer. */
void prepare_resource_queue_sprites(void) {
    relocate_sprite_metadata_pointers(&resource_queue_input_buffer);
    offset_sprite_part_chains(&resource_queue_input_buffer.parts, QUEUE_OTHER_PAGE_OFFSET, CLUT_ID(0, 484),
                              SPRITE_DEFAULT_PAGE_OFFSET);
    runtime_texture_resource_handle = &resource_queue_input_buffer;
}
