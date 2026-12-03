#include "shared/gpu_packets.h"
#include "common.h"
#include "shared/game_work.h"
#include "engine/menu.h"
#include "sdk/libgpu.h"

typedef struct S_80053A88_TILE {
    u32 tag;
    u32 code;
    s16 x0;
    s16 y0;
    s16 w;
    s16 h;
} S_80053A88_TILE;
/* Builds tile and draw-mode packets for each node and links enabled packets into the draw list. */
s32 build_menu_line_tile_packets(MenuLineBody *first_node)
{
    GameWork *work;
    MenuLineBody *node;
    GpuContext *draw_base;
    S_80053A88_TILE *tile;
    DR_MODE *draw_mode;
    s32 tpage;
    GpuContext *next_link;
    u32 addr_mask;
    u32 tag_mask;
    node = first_node;
    work = &g_game_work;
    addr_mask = 0x00FFFFFF;
    tag_mask = 0xFF000000;
    do {
        {
            draw_base = work->draw_buffer;
            tile = draw_base->packetCursor;
            draw_base->packetCursor = tile + 1;
            tile->x0 = node->panel.x;
            tile->y0 = node->panel.y;
            tile->w = node->panel.width;
            tile->h = node->panel.height;
            tile->code = node->panel.color;
            SetTile(tile);
            if (node->panel.flags & 1) {
                SetSemiTrans(tile, 1);
            }
            if (!(node->panel.flags & 2)) {
                tile->tag = (tile->tag & tag_mask) | (work->draw_buffer->orderTag[1] & addr_mask);
                next_link = work->draw_buffer;
                next_link->orderTag[1] = (next_link->orderTag[1] & tag_mask)
                | (((u32)tile) & addr_mask);
            }
            draw_base = work->draw_buffer;
            draw_mode = draw_base->packetCursor;
            draw_base->packetCursor = draw_mode + 1;
            tpage = GetTPage(0, node->panel.blend_mode, 0, 0);
            SetDrawMode(draw_mode, 0, 0, tpage & 0xFFFF, 0);
            if (!(node->panel.flags & 2)) {
                draw_mode->tag = (draw_mode->tag & tag_mask) | (work->draw_buffer->orderTag[1] & addr_mask);
                next_link = work->draw_buffer;
                next_link->orderTag[1] = (next_link->orderTag[1] & tag_mask)
                | (((u32)draw_mode) & addr_mask);
            }
            next_link = *((void **)(((u8 *)node) - 8));
            node = (MenuLineBody *)(((u8 *)next_link) + 0x20);
        }
    } while (next_link != 0);
    return 0;
}
