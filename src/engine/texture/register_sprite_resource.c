#include "common.h"
#include "shared/dungeon_image_buffer.h"
#include "engine/texture.h"
#include "slus.h"

#include "engine/scene.h"

/* Register the bundle and type in three consecutive slots, then upload the buffered sprite sheet to VRAM. */
SpriteBundle *register_and_upload_three_slot_sprite_resource(s32 type_id, SpriteBundle *bundle) {
    s32 clut_id;
    s32 slot_index = get_resource_block_index_from_address(bundle);

    sprite_resource_slots[slot_index].resource = bundle;
    sprite_resource_slots[slot_index].id = type_id;

    sprite_resource_slots[slot_index + 1].resource = bundle;
    sprite_resource_slots[slot_index + 1].id = type_id;

    sprite_resource_slots[slot_index + 2].resource = bundle;
    sprite_resource_slots[slot_index + 2].id = type_id;

    clut_id = (slot_index * 3 + 0x1D2) * 64;
    return upload_image_tiles(bundle, slot_index + 5, clut_id, SPRITE_DEFAULT_PAGE_OFFSET,
                              &dungeon_resource_buffer.sheet);
}
