#include "common.h"
#include "shared/dungeon_image_buffer.h"
#include "engine/texture.h"
#include "slus.h"

#include "engine/scene.h"

/* Registers a sprite bundle and its type in three consecutive slots, then starts loading. */
void *register_sprite_resource(s32 type_id, SpriteBundle *bundle)
{
    s32 load_offset;
    s32 slot_index = get_resource_block_index_from_address(bundle);

    sprite_resource_slots[slot_index].resource = bundle;
    sprite_resource_slots[slot_index].id = type_id;

    sprite_resource_slots[slot_index + 1].resource = bundle;
    sprite_resource_slots[slot_index + 1].id = type_id;

    sprite_resource_slots[slot_index + 2].resource = bundle;
    sprite_resource_slots[slot_index + 2].id = type_id;

    load_offset = (slot_index * 3 + 0x1D2) * 64;
    return upload_image_tiles(bundle, slot_index + 5, load_offset, 0xD, &dungeon_resource_buffer.sheet);
}
