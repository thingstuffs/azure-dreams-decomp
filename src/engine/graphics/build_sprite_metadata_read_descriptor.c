#include "common.h"

/* manual g1 strike 2: preserve the incoming second argument through the call */
#include "engine/graphics.h"
#include "slus.h"
#include "slus/data.h"

/* Builds the shared read request for the metadata of a sprite resource. */
CdReadCommand *build_sprite_metadata_read_descriptor(s16 record_id, struct SpriteBundle *destination) {
    s32 count;
    s32 offset;

    if (record_id == 0x38) {
        offset = 0x421F;
        count = 0x4E;
    } else {
        if (record_id >= 0x3A) {
            offset = ((record_id - 0x3A) * 0x2B) + 0x1B8D;
        } else {
            offset = ((record_id - 1) * 0x2B) + 0x56D6;
        }
        count = 0x1A;
    }
    pack_tagged_resource_descriptor(count, destination, &sprite_metadata_read_descriptor, offset);
    return &sprite_metadata_read_descriptor;
}
