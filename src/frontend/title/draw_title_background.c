#include "engine/graphics/sprite_packet.h"
#include "common.h"
#include "shared/gpu_packets.h"
#include "shared/game_work.h"
#include "frontend/settings.h"
#include "frontend/settings/controller_body.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_types.h"
#include "shared/entity.h"
#include "shared/object_node.h"






/* Draws the picture of the title screen, two by two parts of 256 pixels. */
s32 draw_title_background(TitleMenuBody *menu, ObjectPosition *position, struct SpriteFrameState *unused_sprite)
{
    TexturedSpritePacket *sprite;
    DR_MODE *draw_mode;
    ObjectNodeHeader *next_entry;
    s32 row;
    s32 column;
    s32 texture_page;
    s32 base_y;

    GameWork *draw_work = &g_game_work;
    for (;;) {
        row = 0;
        do {
            column = 1;
            base_y = row << 8;
            do {
                sprite = draw_work->draw_buffer->packetCursor;
                draw_work->draw_buffer->packetCursor = sprite + 1;
                sprite->color_code = COLOR_NEUTRAL;
                SetSprt(sprite);
                SetShadeTex(sprite, 1);
                sprite->x = column << 8;
                sprite->y = base_y - position->y.w.i;
                sprite->width = 0x100;
                sprite->height = 0x100;
                sprite->tex.halves.uv = 0;
                sprite->tex.halves.attr = GetClut(0, TITLE_BACKGROUND_CLUT_Y);
                addPrim(&draw_work->draw_buffer->orderTag[TITLE_BACKGROUND_OT], sprite);

                draw_mode = draw_work->draw_buffer->packetCursor;
                draw_work->draw_buffer->packetCursor = draw_mode + 1;
                texture_page = GetTPage(TEXTURE_8BIT, BLEND_RATE_HALF, (0x200 + column * 0x80), base_y);
                SetDrawMode(draw_mode, 0, GPU_DITHER_OFF, texture_page & 0xFFFF, 0);
                column--;
                addPrim(&draw_work->draw_buffer->orderTag[TITLE_BACKGROUND_OT], draw_mode);
            } while (column >= 0);
            row++;
        } while (row < TITLE_BACKGROUND_ROWS);

        next_entry = NODE_HEADER(menu)->chain_next;
        if (next_entry == 0) {
            return 0;
        }
        menu = NODE_BODY(next_entry);
        position = next_entry->position;
    }
}
