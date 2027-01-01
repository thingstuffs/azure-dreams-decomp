#include "engine/texture/sprite_resources.h"
#include "common.h"
#include "shared/monster_ids.h"
#include "slus.h"
#include "engine/texture/sprite_resource_base_data.h"
#include "engine/texture.h"

#include "engine/scene.h"

/* Records an object's slot and type, with a separate handler for type 0x38. */
SpriteBundle *register_and_upload_sprite_resource(s32 object_type, SpriteBundle *bundle) {
    SpriteSheetImage **image_buffer_slot;
    s32 slot;
    s32 special_type = MONSTER_BELDO_LARGE;

    if (object_type != special_type) {
        image_buffer_slot = &sprite_resource_image_buffer;
        slot = get_resource_block_index_from_address(bundle);
        sprite_resource_slots[slot].resource = bundle;
        sprite_resource_slots[slot].id = object_type;
        return upload_image_tiles(bundle, slot + 5,
                                  ((slot * 3) + 0x1D2) << CLUT_Y_SHIFT,
                                  SPRITE_DEFAULT_PAGE_OFFSET, image_buffer_slot[0]);
    }
    return register_and_upload_three_slot_sprite_resource(special_type, bundle);
}
