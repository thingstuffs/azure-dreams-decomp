#include "shared/object_node.h"
#include "engine/graphics/sprite_packet.h"
#include "shared/gpu_packets.h"
#include "common.h"
#include "shared/game_work.h"
#include "frontend/settings.h"
#include "sdk/libgpu.h"

/* Builds layered sprite tiles and texture-page commands for each linked node. */
s32 build_settings_sprite_tiles(SettingsScreenBody *node_data, ObjectPosition *position,
                                struct SpriteFrameState *unused_sprite) {
    s32 layer_offset;
    s32 tile_row;
    s32 tile_col;
    s32 tile_y;
    u16 scroll_y;
    s32 screen_y;
    s16 screen_x;
    TexturedSpritePacket *sprite;
    DR_MODE *draw_mode;
    ObjectNodeHeader *next_node;
    GpuContext *ctx;

    GameWork *draw_work = &g_game_work;

    do {
        layer_offset = 2;
        do {
            tile_row = 0;
            do {
                tile_col = 1;
                tile_y = tile_row << 8;
                do {
                    sprite = draw_work->draw_buffer->packetCursor;
                    draw_work->draw_buffer->packetCursor = sprite + 1;
                    sprite->color_code = 0x505050;
                    SetSprt(sprite);
                    SetSemiTrans(sprite, GPU_SEMITRANS_ON);
                    screen_x = tile_col;
                    screen_x <<= 8;
                    screen_x += layer_offset;
                    sprite->x = screen_x;
                    scroll_y = position->y.w.i;
                    sprite->width = 256;
                    sprite->height = 256;
                    sprite->tex.halves.uv = 0;
                    screen_y = (tile_y - scroll_y) + layer_offset;
                    sprite->y = screen_y;
                    sprite->tex.halves.attr = GetClut(0, TITLE_BACKGROUND_CLUT_Y);
                    addPrim(&draw_work->draw_buffer->orderTag[TITLE_BACKGROUND_OT], sprite);

                    ctx = draw_work->draw_buffer;
                    draw_mode = ctx->packetCursor;
                    ctx->packetCursor = draw_mode + 1;
                    SetDrawMode(draw_mode, 0, GPU_DITHER_OFF,
                                GetTPage(TEXTURE_8BIT, BLEND_RATE_ADD_QUARTER, (512 + tile_col * 128), tile_y) & 0xFFFF,
                                NULL);
                    tile_col -= 1;
                    addPrim(&draw_work->draw_buffer->orderTag[TITLE_BACKGROUND_OT], draw_mode);
                } while (tile_col >= 0);
                tile_row += 1;
            } while (tile_row < TITLE_BACKGROUND_ROWS);
            layer_offset -= 1;
        } while (layer_offset >= 0);

        next_node = NODE_HEADER(node_data)->chain_next;
        if (next_node == NULL) {
            break;
        }
        node_data = NODE_BODY(next_node);
        position = next_node->position;
    } while (1);
    return 0;
}
