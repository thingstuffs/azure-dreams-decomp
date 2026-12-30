#include "shared/object_node.h"
#include "engine/graphics/sprite_packet.h"
#include "engine/text/glyph_body.h"
#include "shared/gpu_packets.h"
#include "common.h"
#include "shared/game_work.h"
#include "engine/item.h"
#include "sdk/libgpu.h"
#include "engine/graphics.h"

/* Builds character sprites and draw modes for a linked list of text records. */
s32 build_text_glyph_sprites(TextGlyphBody *first_text, struct ObjectPosition *unused_position,
                             struct SpriteFrameState *unused_sprite) {
    TextGlyphBody *text_record = first_text;
    GameWork *draw_work = &g_game_work;
    TextGlyphBody *text;
    int texture_page;
    ObjectNodeHeader *next_node;
    do {
        DR_MODE *draw_mode;
        s32 char_index = 0;
        s32 cursor_x;
        text = text_record;
        cursor_x = text->x;
        if (text->text[0] != 0) {
            do {
                u8 glyph_rect[4];
                TexturedSpritePacket *sprite;
                decode_glyph_rectangle(glyph_rect, text->text[char_index]);
                sprite = draw_work->draw_buffer->packetCursor;
                draw_work->draw_buffer->packetCursor = sprite + 1;
                sprite->x = cursor_x;
                sprite->y = text->y;
                sprite->tex.halves.attr = text->clut;
                sprite->color_code = text->color;
                sprite->tex.bytes.u = glyph_rect[0];
                sprite->tex.bytes.v = glyph_rect[1];
                sprite->width = glyph_rect[2];
                sprite->height = glyph_rect[3];
                cursor_x += glyph_rect[2];
                SetSprt(sprite);
                if (text->flags & TEXT_SEMI_TRANS) {
                    SetSemiTrans(sprite, GPU_SEMITRANS_ON);
                }
                if (!(text->flags & TEXT_HIDDEN)) {
                    addPrim(&draw_work->draw_buffer->orderTag[0], sprite);
                }
                char_index++;
            }
            while (text->text[char_index] != 0);
        }
        draw_mode = draw_work->draw_buffer->packetCursor;
        draw_work->draw_buffer->packetCursor = draw_mode + 1;
        SetDrawMode(draw_mode, 0, GPU_DITHER_OFF, texture_page = GetTPage(TEXTURE_4BIT, text->blend_mode, 960,
                                                                          0) & 0xFFFF, NULL);
        addPrim(&draw_work->draw_buffer->orderTag[0], draw_mode);
        next_node = NODE_HEADER(text_record)->chain_next;
        if (next_node == NULL)
            break;
        text_record = NODE_BODY(next_node);
    }
    while (1);
    return 0;
}
