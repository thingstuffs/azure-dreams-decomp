#include "engine/graphics/texture_decode.h"
#include "engine/graphics/pack_texture_into_vram_wide.h"

#include "engine/graphics.h"
#include "sdk/libgpu.h"

/* Packs and uploads a texture in a 64-word by 256-row VRAM area, resetting on a generation change. */
void pack_texture_into_vram_wide(SpritePartCommand *part, SpriteBundle *bundle, s32 data_offset) {
    RECT rect;
    u32 unsigned_width;
    s32 width_words;

    if (g_game_work.frame_counter != wide_texture_pack_generation) {
        wide_texture_pack_column_width = 0;
        wide_texture_pack_y = 0;
        wide_texture_pack_x = 0;
        wide_texture_pack_generation = g_game_work.frame_counter;
    }

    width_words = (part->data.texture.width + 3) / 4;
    rect.w = width_words;

    rect.h = part->data.texture.height + 1;

    if ((wide_texture_pack_y + rect.h) >= 0x100) {
        wide_texture_pack_y = 0;
        wide_texture_pack_x += wide_texture_pack_column_width;
    }

    unsigned_width = width_words;

    if ((wide_texture_pack_x + width_words) >= 0x40) {
        if (wide_texture_pack_column_width) {
            wide_texture_pack_column_width = 0;
            wide_texture_pack_y = 0;
            wide_texture_pack_x = 0;
        } else {
            wide_texture_pack_column_width = 0;
            wide_texture_pack_y = 0;
            wide_texture_pack_x = 0;
        }
    }
    if (wide_texture_pack_column_width < unsigned_width) {
        wide_texture_pack_column_width = width_words;
    }

    rect.x = wide_texture_pack_x + ((part->tpage << 6) & TPAGE_VRAM_X_MASK);
    rect.y = wide_texture_pack_y + ((part->tpage << 4) & TPAGE_VRAM_Y_MASK);

    part->data.texture.u0 = wide_texture_pack_x << 2;
    part->data.texture.v0 = wide_texture_pack_y;
    wide_texture_pack_y += rect.h;

    decode_upload_image_from_wrapping_buffer((bundle->image_data + data_offset), &rect);
}
u16 wide_texture_pack_x = 0;
u16 wide_texture_pack_y = 0;
u16 wide_texture_pack_column_width = 0;
u16 wide_texture_pack_generation = 0;
