#include "shared/gpu_packets.h"
#include "common.h"
#include "shared/game_work.h"
#include "engine/menu.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "shared/object_node.h"

/* Builds tile and draw-mode packets for each node and links enabled packets into the draw list. */
s32 build_menu_line_tile_packets(MenuLineBody *first_node, struct ObjectPosition *unused_position,
                                 struct SpriteFrameState *unused_sprite) {
    GameWork *work;
    MenuLineBody *node;
    GpuContext *draw_base;
    TILE *tile;
    DR_MODE *draw_mode;
    ObjectNodeHeader *next;
    node = first_node;
    work = &g_game_work;
    do {
        draw_base = work->draw_buffer;
        tile = draw_base->packetCursor;
        draw_base->packetCursor = tile + 1;
        tile->x0 = node->panel.x;
        tile->y0 = node->panel.y;
        tile->w = node->panel.width;
        tile->h = node->panel.height;
        __builtin_memcpy(&tile->r0, &node->panel.color, sizeof(node->panel.color));
        SetTile(tile);
        if (node->panel.flags & MENU_LINE_SEMI_TRANS) {
            SetSemiTrans(tile, GPU_SEMITRANS_ON);
        }
        if (!(node->panel.flags & MENU_LINE_HIDDEN)) {
            addPrim(&work->draw_buffer->orderTag[1], tile);
        }
        draw_base = work->draw_buffer;
        draw_mode = draw_base->packetCursor;
        draw_base->packetCursor = draw_mode + 1;
        SetDrawMode(draw_mode, 0, GPU_DITHER_OFF, GetTPage(TEXTURE_4BIT, node->panel.blend_mode, 0, 0) & 0xFFFF, NULL);
        if (!(node->panel.flags & MENU_LINE_HIDDEN)) {
            addPrim(&work->draw_buffer->orderTag[1], draw_mode);
        }
        next = NODE_HEADER(node)->chain_next;
        if (next == NULL) {
            break;
        }
        node = NODE_BODY(next);
    } while (1);
    return 0;
}
