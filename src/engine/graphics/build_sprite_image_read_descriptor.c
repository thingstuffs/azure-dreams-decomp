#include "common.h"

/* manual g1 strike 2: preserve the incoming second argument through the call */
#include "engine/graphics.h"
#include "slus.h"
#include "slus/data.h"

/* Builds the shared read request for the image of a sprite resource. */
CdReadCommand *build_sprite_image_read_descriptor(s16 entry_id, u8 *destination) {
    s32 entry_offset;

    if (entry_id == 0x38) {
        entry_offset = 0x426D;
    } else if (entry_id >= 0x3A) {
        entry_offset = ((entry_id - 0x3A) * 0x2B) + 0x1BA7;
    } else {
        entry_offset = ((entry_id - 1) * 0x2B) + 0x56F0;
    }
    pack_tagged_resource_descriptor(0x11, destination, &sprite_image_read_descriptor, entry_offset);
    return &sprite_image_read_descriptor;
}
