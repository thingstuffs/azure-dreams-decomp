#include "common.h"

#include "engine/graphics.h"
#include "slus.h"
#include "slus/data.h"
#include "shared/disc_layout.h"
#include "shared/monster_ids.h"

/* Builds the shared read request for the image of a sprite resource. */
CdReadCommand *build_sprite_image_read_descriptor(s16 entry_id, struct SpriteSheetImage *destination) {
    s32 entry_offset;

    if (entry_id == MONSTER_BELDO_LARGE) {
        entry_offset = DISC_BELDO_LARGE_SPRITES + BELDO_LARGE_BUNDLE_SECTORS;
    } else if (entry_id >= FIRST_TOWN_SPRITE_RESOURCE) {
        entry_offset = ((entry_id - FIRST_TOWN_SPRITE_RESOURCE) * SPRITE_RESOURCE_SECTORS) +
                       (DISC_TOWN_SPRITES + SPRITE_BUNDLE_SECTORS);
    } else {
        entry_offset = ((entry_id - 1) * SPRITE_RESOURCE_SECTORS) + (DISC_MONSTER_SPRITES + SPRITE_BUNDLE_SECTORS);
    }
    pack_tagged_resource_descriptor(SPRITE_IMAGE_SECTORS, destination, &sprite_image_read_descriptor, entry_offset);
    return &sprite_image_read_descriptor;
}
