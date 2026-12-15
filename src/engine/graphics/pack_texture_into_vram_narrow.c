#include "engine/graphics/texture_decode.h"
#include "slus/owned_80047468.h"

#include "engine/graphics.h"

/* Packs and uploads a texture in a 32-word by 128-row VRAM area, resetting on a generation change. */
void pack_texture_into_vram_narrow(SpritePartCommand *part, SpriteBundle *bundle, s32 data_offset)
{
    int vram_x;
    s32 word_width;
    u32 unsigned_width;
    RECT rect;

    if (g_game_work.frame_counter != narrow_texture_pack_generation) {
        narrow_texture_pack_column_width = 0;
        narrow_texture_pack_y = 0;
        narrow_texture_pack_x = 0;
        narrow_texture_pack_generation = g_game_work.frame_counter;
    }
    word_width = (part->data.texture.width + 3) / 4;
    rect.w = (s16)word_width;
    rect.h = part->data.texture.height + 1;
    if ((narrow_texture_pack_y + rect.h) >= 0x80) {
        narrow_texture_pack_y = 0;
        narrow_texture_pack_x += narrow_texture_pack_column_width;
    }
    unsigned_width = (u32)word_width;
    if ((narrow_texture_pack_x + word_width) >= 0x20) {
        if (narrow_texture_pack_column_width) {
            narrow_texture_pack_column_width = 0;
            narrow_texture_pack_y = 0;
            narrow_texture_pack_x = 0;
        } else {
            narrow_texture_pack_column_width = 0;
            narrow_texture_pack_y = 0;
            narrow_texture_pack_x = 0;
        }
    }
    if (((u16)narrow_texture_pack_column_width) < unsigned_width) {
        narrow_texture_pack_column_width = (u16)word_width;
    }
    vram_x = (narrow_texture_pack_x + ((part->tpage << 6) & 0x3C0)) + 0x20;
    rect.x = vram_x;
    rect.y = (narrow_texture_pack_y + ((part->tpage * 0x10) & 0x100)) + 0x80;
    part->data.texture.u0 = (((u8)narrow_texture_pack_x) * 4) - 0x80;
    part->data.texture.v0 = ((u8)narrow_texture_pack_y) + 0x80;
    narrow_texture_pack_y += rect.h;
    decode_upload_image_from_wrapping_buffer((bundle->image_data + data_offset), &rect);
}
u16 narrow_texture_pack_x = 0;
u16 narrow_texture_pack_y = 0;
u16 narrow_texture_pack_column_width = 0;
u16 narrow_texture_pack_generation = 0;
