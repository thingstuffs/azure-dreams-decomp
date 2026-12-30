#include "common.h"

#include "engine/sprite.h"

/* Gives a sprite's tiles their places in VRAM (flag 2) and uploads their textures there (flag 1). */
void assign_and_upload_sprite_tiles(SpritePackTile *records, struct SpriteBundle **image_ref, s32 operation_flags) {
    SpritePackTile *record;
    struct SpriteBundle **image_ref_ptr;
    s32 *data_offset_ptr;
    s32 assign_position;
    s32 upload_image;

    record = records;
    image_ref_ptr = image_ref;
    data_offset_ptr = (s32 *)record;
    assign_position = operation_flags & 2;
    upload_image = operation_flags & 1;
    while (1) {
        if ((record->flags & 0x60) == 0) {
            data_offset_ptr--;
            if (assign_position != 0) {
                assign_sprite_pack_position(record, *image_ref_ptr);
            }
            if (upload_image != 0) {
                upload_tile_texture(record, *image_ref_ptr, *data_offset_ptr);
            }
        }
        if ((record->flags & 0x80) != 0) {
            record++;
            break;
        }
        record++;
    }
}
