#include "engine/graphics/sprite_scratch.h"
#include "town/player/record.h"
#include "common.h"
#include "shared/gpu_packets.h"
#include "shared/entity.h"
#include "shared/entity_objects.h"
#include "shared/tile_object.h"
#include "shared/game_work.h"
#include "shared/gpu_packets.h"
#include "shared/position_query.h"
#include "shared/position_views.h"
#include "engine/graphics.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "town/map.h"
#include "town/map/position.h"
#include "town/player.h"
#include "town/player/overlay_height_data.h"
#include "town/data.h"



#define CUR_CTX (work->draw_buffer)
#define CUR_PAGE (g_game_work.draw_buffer)

/* Draws the entry and its height-dependent textured and solid overlays. */
s32 draw_player_with_terrain_overlay(TownPlayerRecord *unused_player, ObjectPosition *unused_position, SpriteFrameState *unused_sprite) {
    s32 page_offset;
    s32 texture_y;
    s32 uv_sum;
    s32 rounded_texture_y;
    s16 draw_y;
    s16 draw_x;
    s32 rect_y;
    s32 texture_top;
    s32 bottom;
    s32 alternate_page;
    s16 page_index;
    s32 overlay_height;
    s32 height_index;
    u16 saved_draw_param;
    u32 saved_flags;
    u16 rotation;
    u16 quad_x;
    void *primitive;
    /* Each quad keeps its final signed Y store ahead of the ordering-table load. */
    POLY_FT4 *textured;
    POLY_F4 *flat;
    SpriteFrameState *entry;
    ObjectPosition *coord;
    PlayerOverlayTextureRect *texture_rect;
    SpriteFrameState *draw_entry;
    u16 *draw_flags; /* the flags read goes through it: as a member read it moves above the scratchpad stores */
    GpuContext *draw_ctx;
    GameWork *work;
    SpriteQuadScratch *scratch_control;
    s16 *scratch_x;
    s16 *scratch_y;
    u32 rect_height;
    u32 fill_height;

    work = &g_game_work;
    entry = &reference_tile_object;
    alternate_page = CUR_PAGE != upper_draw_context;
    rotation = entry->depth_bias;
    page_index = alternate_page;
    if (!(entry->flags & SPRITE_HIDDEN)) {
        coord = &view_reference_entity;
        overlay_height_in_range = 0;
        height_index = get_cell_height_limit_group(read_map_cell_at_world_position(coord->x.w.i,
            coord->y.w.i) & 0xFFFF);
        if (height_index != 0) {
            overlay_height = (coord->z.w.i - terrain_height_limits[height_index]) / 2 + 6;
            if ((u16)(overlay_height - 1) < 0x3F) {
                overlay_height_in_range = 1;
                SPRITE_SCRATCH->vertex_y_offset = 0;
                project_sprite_commands(NULL, coord, player_overlay_sprite_frame_state,
                    (rotation + town_overlay_depth_bias));
                scratch_control = (void *)0;
                scratch_control = SPRITE_SCRATCH;
                scratch_control->vertex_y_offset = 0;
                project_sprite_commands(&town_player_record, coord, entry,
                    (rotation + town_overlay_depth_bias));
                primitive = CUR_PAGE->packetCursor; CUR_PAGE->packetCursor += 0xC;
                SetDrawArea(primitive, &CUR_PAGE->draw.clip);
                AddPrim(&CUR_PAGE->orderTag[496], primitive);
                textured = CUR_PAGE->packetCursor;
                CUR_PAGE->packetCursor = textured + 1;
                /* BYTES: The colour and code bytes are stored as one word; four byte stores or setRGB0 change the unit. */
                *(u32 *)&textured->r0 = COLOR_NEUTRAL;
                SetPolyFT4(textured);
                texture_rect = &player_overlay_texture_rect;
                textured->tpage = GetTPage(TEXTURE_16BIT, BLEND_RATE_SUBTRACT,
                    player_overlay_texture_rect.x & ~0xFF,
                    texture_rect->y & ~0xFF);
                SetSemiTrans(textured, 1);
                textured->u0 = player_overlay_texture_rect.x % 0x100;
                textured->v0 = texture_rect->y % 0x100;
                textured->u1 = (player_overlay_texture_rect.x % 0x100) + texture_rect->width;
                textured->v1 = texture_rect->y % 0x100;
                textured->u2 = player_overlay_texture_rect.x % 0x100;
                textured->v2 = (texture_rect->y % 0x100) + texture_rect->height;
                textured->u3 = (player_overlay_texture_rect.x % 0x100) + texture_rect->width;
                texture_y = texture_rect->y;
                if (texture_y < 0) {
                    rounded_texture_y = texture_y + 0xFF;
                    page_offset = alternate_page;
                } else {
                    rounded_texture_y = texture_y;
                    page_offset = page_index;
                }
                uv_sum = texture_y - ((rounded_texture_y >> 8) * 0x100) +
                         (u8)texture_rect->height;
                textured->v3 = uv_sum;
                {
                    RECT *rect;
                    u32 edge_height;
                    rect = &player_overlay_draw_rect;
                    quad_x = rect->x;
                    rect_y = rect->y;
                    page_offset = page_index;
                    if (page_offset != 0) {
                        rect_y -= 0xE0;
                    }
                    textured->x0 = quad_x;
                    textured->y0 = rect_y;
                    textured->x1 = quad_x + rect->w;
                    textured->y1 = rect_y;
                    textured->x2 = quad_x;
                    rect_height = (u16)rect->h;
                    textured->y2 = rect_y + rect_height;
                    textured->x3 = quad_x + rect->w;
                    rect_height = (u16)rect->h;
                    textured->y3 = rect_y + rect_height;
                    AddPrim(&CUR_CTX->orderTag[496], textured);
                    flat = CUR_CTX->packetCursor;
                    CUR_CTX->packetCursor = flat + 1;
                    flat->green = flat->red = 0x40;
                    flat->blue = 0xC0;
                    SetPolyF4(flat);
                    SetSemiTrans(flat, 0);
                    flat->x0 = quad_x;
                    fill_height = (u16)rect->h;
                    flat->y0 = rect_y + fill_height - overlay_height;
                    flat->x1 = quad_x + rect->w;
                    edge_height = (u16)rect->h;
                    flat->x2 = quad_x;
                    flat->y1 = rect_y + edge_height - overlay_height;
                    fill_height = (u16)rect->h;
                    flat->y2 = rect_y + fill_height;
                    flat->x3 = quad_x + rect->w;
                    fill_height = (u16)rect->h;
                    flat->y3 = rect_y + fill_height;
                    AddPrim(&CUR_CTX->orderTag[496], flat);
                    flat = CUR_CTX->packetCursor;
                    CUR_CTX->packetCursor = flat + 1;
                    flat->red = flat->green = flat->blue = 0;
                    SetPolyF4(flat);
                    SetSemiTrans(flat, 0);
                    flat->x0 = quad_x;
                    flat->y0 = rect_y;
                    flat->x1 = quad_x + rect->w;
                    flat->y1 = rect_y;
                    flat->x2 = quad_x;
                    rect_height = (u16)rect->h;
                    flat->y2 = rect_y + rect_height;
                    flat->x3 = quad_x + rect->w;
                    rect_height = (u16)rect->h;
                    flat->y3 = rect_y + rect_height;
                    AddPrim(&CUR_CTX->orderTag[496], flat);
                    primitive = CUR_CTX->packetCursor; CUR_CTX->packetCursor += 0xC;
                    SetDrawArea(primitive, rect);
                    AddPrim(&CUR_CTX->orderTag[496], primitive);
                }
                draw_entry = &reference_tile_object;
                quad_x = texture_rect->x;
                texture_top = texture_rect->y;
                saved_flags = draw_entry->flags;
                saved_draw_param = draw_entry->tpage_abr;
                if (page_offset != 0) {
                    texture_top -= 0xE0;
                }
                draw_x = quad_x + 0x20;
                draw_y = texture_top + 0x39;
                scratch_x = &SPRITE_SCRATCH->position.vx;
                scratch_y = &SPRITE_SCRATCH->position.vy;
                *scratch_x = draw_x;
                *scratch_y = draw_y;
                draw_entry->tpage_abr = BLEND_SUBTRACT;
                draw_flags = &draw_entry->flags;
                draw_entry->flags = *draw_flags | SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                draw_sprite_parts(0, draw_entry, 0x1F0);
                scratch_x = (void *)0;
                scratch_y = (void *)0;
                scratch_x = &SPRITE_SCRATCH->position.vx;
                scratch_y = &SPRITE_SCRATCH->position.vy;
                *scratch_x = draw_x;
                *scratch_y = draw_y;
                draw_entry->tpage_abr = BLEND_ADD;
                draw_flags = &draw_entry->flags;
                draw_entry->flags = *draw_flags & 0xFFF3;
                draw_sprite_parts(0, draw_entry, 0x1F0);
                draw_ctx = CUR_CTX;
                draw_entry->flags = saved_flags;
                draw_entry->tpage_abr = saved_draw_param;
                primitive = draw_ctx->packetCursor; draw_ctx->packetCursor += 0xC;
                SetPriority(primitive, 0, 0);
                AddPrim(&CUR_CTX->orderTag[496], primitive);
                flat = CUR_CTX->packetCursor;
                CUR_CTX->packetCursor = flat + 1;
                flat->red = flat->green = flat->blue = 0xFF;
                SetPolyF4(flat);
                SetSemiTrans(flat, 0);
                flat->x0 = quad_x;
                flat->y0 = texture_top;
                flat->x1 = quad_x + texture_rect->width;
                flat->y1 = texture_top;
                flat->x2 = quad_x;
                bottom = texture_top + texture_rect->height;
                flat->y2 = bottom;
                flat->x3 = quad_x + texture_rect->width;
                bottom = texture_top + texture_rect->height;
                flat->y3 = bottom;
                AddPrim(&CUR_CTX->orderTag[496], flat);
                primitive = CUR_CTX->packetCursor; CUR_CTX->packetCursor += 0xC;
                SetPriority(primitive, 0, 1);
                AddPrim(&CUR_CTX->orderTag[496], primitive);
                primitive = CUR_CTX->packetCursor; CUR_CTX->packetCursor += 0xC;
                SetDrawArea(primitive, texture_rect);
                AddPrim(&CUR_CTX->orderTag[496], primitive);
                return 0;
            }
        }
        scratch_control = SPRITE_SCRATCH;
        scratch_control->vertex_y_offset = 0;
        project_sprite_commands(&town_player_record, coord, entry, (rotation + town_overlay_depth_bias));
        return 0;
    }
    return 0;
}
