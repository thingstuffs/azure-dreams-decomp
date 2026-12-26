#include "common.h"

#include "engine/graphics.h"
#include "slus.h"
#include "slus/data.h"
#include "shared/disc_layout.h"
#include "shared/monster_ids.h"

/* Builds the shared read request for the metadata of a sprite resource. */
CdReadCommand *build_sprite_metadata_read_descriptor(s16 record_id, struct SpriteBundle *destination) {
    s32 count;
    s32 offset;

    if (record_id == MONSTER_BELDO_LARGE) {
        offset = DISC_BELDO_LARGE_SPRITES;
        count = BELDO_LARGE_BUNDLE_SECTORS;
    } else {
        if (record_id >= FIRST_TOWN_SPRITE_RESOURCE) {
            offset = ((record_id - FIRST_TOWN_SPRITE_RESOURCE) * SPRITE_RESOURCE_SECTORS) + DISC_TOWN_SPRITES;
        } else {
            offset = ((record_id - 1) * SPRITE_RESOURCE_SECTORS) + DISC_MONSTER_SPRITES;
        }
        count = SPRITE_BUNDLE_SECTORS;
    }
    pack_tagged_resource_descriptor(count, destination, &sprite_metadata_read_descriptor, offset);
    return &sprite_metadata_read_descriptor;
}
