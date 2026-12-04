#include "common.h"


#include "engine/sprite.h"

struct S_80048870_rec;
extern void upload_tile_texture(SpritePackTile *, struct S_80048870_rec *, s32);

/* Advances scroll state and uploads images for eligible records according to operation flags. */
void process_sprite_scroll_and_texture_uploads(SpritePackTile *records, u32 *image_ref, s32 operation_flags)
{
    SpritePackTile *record;
    u32 *image_ref_ptr;
    s32 *data_offset_ptr;
    s32 advance_scroll;
    s32 upload_image;

    record = records;
    image_ref_ptr = image_ref;
    data_offset_ptr = (s32 *)record;
    advance_scroll = operation_flags & 2;
    upload_image = operation_flags & 1;
    while (1) {
        if ((record->flags & 0x60) == 0) {
            data_offset_ptr--;
            if (advance_scroll != 0) {
                assign_sprite_pack_position(record, *image_ref_ptr);
            }
            if (upload_image != 0) {
                upload_tile_texture(record,
                    (struct S_80048870_rec *)(unsigned long)*image_ref_ptr,
                    *data_offset_ptr);
            }
        }
        if ((record->flags & 0x80) != 0) {
            record++;
            break;
        }
        record++;
    }
}
