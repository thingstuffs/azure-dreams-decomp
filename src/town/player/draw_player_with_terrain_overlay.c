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

#define QUEUE_OVERLAY_AREA(packet, ctx, area) { \
    (packet) = (ctx)->packetCursor; \
    (ctx)->packetCursor += sizeof(DR_AREA); \
    SetDrawArea((packet), (area)); \
    AddPrim(&(ctx)->orderTag[OVERLAY_OT_SLOT], (packet)); \
}

#define QUEUE_OVERLAY_PRIORITY(packet, pool, ctx, check_mask) { \
    (packet) = (pool)->packetCursor; \
    (pool)->packetCursor += sizeof(DR_PRIO); \
    SetPriority((packet), 0, (check_mask)); \
    AddPrim(&(ctx)->orderTag[OVERLAY_OT_SLOT], (packet)); \
}

static __inline__ void draw_overlay_pass(SpriteFrameState *sprite, s16 x, s16 y, u16 blend)
{
    u16 *flags;

    SPRITE_SCRATCH->position.vx = x;
    SPRITE_SCRATCH->position.vy = y;
    sprite->tpage_abr = blend;
    /* Each pass starts with the current sprite flags. */
    flags = &sprite->flags;
    if (blend == BLEND_SUBTRACT) {
        sprite->flags = *flags | SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
    } else {
        sprite->flags = *flags & ~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
    }
    draw_sprite_parts(0, sprite, OVERLAY_OT_SLOT);
}

#define SET_OVERLAY_RECT(quad, x, y, width, height) { \
    u16 quad_height; \
    s32 bottom_y; \
    (quad)->x0 = (x); \
    (quad)->y0 = (y); \
    (quad)->x1 = (x) + (width); \
    (quad)->y1 = (y); \
    (quad)->x2 = (x); \
    quad_height = (height); \
    bottom_y = (y) + quad_height; \
    (quad)->y2 = bottom_y; \
    (quad)->x3 = (x) + (width); \
    quad_height = (height); \
    bottom_y = (y) + quad_height; \
    (quad)->y3 = bottom_y; \
}

/* Draws the town player; where the terrain calls for it, with a colored band over the lower part of the sprite. */
s32 draw_player_with_terrain_overlay(TownPlayerRecord *unused_player, ObjectPosition *unused_position, SpriteFrameState *unused_sprite) {
    s32 shift_page_y;
    s32 texture_y;
    s32 bottom_v;
    s32 biased_texture_y;
    s16 draw_y;
    s16 draw_x;
    s32 rect_y;
    s32 texture_top;
    s32 alternate_page;
    s16 page_index;
    s32 overlay_height;
    s32 height_index;
    u16 saved_tpage_abr;
    u32 saved_flags;
    u16 depth_bias;
    u16 quad_x;
    void *state_packet;
    /* Each quad keeps its final signed Y store ahead of the ordering-table load. */
    POLY_FT4 *textured;
    POLY_F4 *flat;
    SpriteFrameState *player_sprite;
    ObjectPosition *coord;
    PlayerOverlayTextureRect *texture_rect;
    SpriteFrameState *draw_entry;
    GpuContext *draw_ctx;
    GameWork *work;
    SpriteQuadScratch *scratch_control;
    u32 draw_rect_height;

    work = &g_game_work;
    player_sprite = &reference_tile_object;
    alternate_page = CUR_PAGE != upper_draw_context;
    depth_bias = player_sprite->depth_bias;
    page_index = alternate_page;
    if (!(player_sprite->flags & SPRITE_HIDDEN)) {
        coord = &view_reference_entity;
        overlay_height_in_range = 0;
        height_index = get_cell_height_limit_group(read_map_cell_at_world_position(coord->x.w.i,
            coord->y.w.i) & 0xFFFF);
        if (height_index != 0) {
            overlay_height = (coord->z.w.i - terrain_height_limits[height_index]) / 2 + OVERLAY_HEIGHT_BIAS;
            if ((u16)(overlay_height - 1) < OVERLAY_MAX_HEIGHT) {
                overlay_height_in_range = 1;
                SPRITE_SCRATCH->vertex_y_offset = 0;
                project_sprite_commands(NULL, coord, &player_overlay_sprite_frame_state,
                    (depth_bias + town_overlay_depth_bias));
                scratch_control = SPRITE_SCRATCH;
                scratch_control->vertex_y_offset = 0;
                project_sprite_commands(&town_player_record, coord, player_sprite,
                    (depth_bias + town_overlay_depth_bias));

                /* AddPrim prepends, so the GPU restores the clip last. */
                QUEUE_OVERLAY_AREA(state_packet, CUR_PAGE, &CUR_PAGE->draw.clip);
                textured = CUR_PAGE->packetCursor;
                CUR_PAGE->packetCursor = textured + 1;
                textured->color.word = COLOR_NEUTRAL;
                SetPolyFT4(textured);
                texture_rect = &player_overlay_texture_rect;
                textured->tpage = GetTPage(TEXTURE_16BIT, BLEND_RATE_SUBTRACT,
                    player_overlay_texture_rect.x & ~(OVERLAY_PAGE_SIZE - 1),
                    texture_rect->y & ~(OVERLAY_PAGE_SIZE - 1));
                SetSemiTrans(textured, GPU_SEMITRANS_ON);
                textured->u0 = player_overlay_texture_rect.x % OVERLAY_PAGE_SIZE;
                textured->v0 = texture_rect->y % OVERLAY_PAGE_SIZE;
                textured->u1 = (player_overlay_texture_rect.x % OVERLAY_PAGE_SIZE) + texture_rect->width;
                textured->v1 = texture_rect->y % OVERLAY_PAGE_SIZE;
                textured->u2 = player_overlay_texture_rect.x % OVERLAY_PAGE_SIZE;
                textured->v2 = (texture_rect->y % OVERLAY_PAGE_SIZE) + texture_rect->height;
                textured->u3 = (player_overlay_texture_rect.x % OVERLAY_PAGE_SIZE) + texture_rect->width;
                texture_y = texture_rect->y;
                if (texture_y < 0) {
                    biased_texture_y = texture_y + (OVERLAY_PAGE_SIZE - 1);
                    shift_page_y = alternate_page;
                } else {
                    biased_texture_y = texture_y;
                    shift_page_y = page_index;
                }
                bottom_v = texture_y - ((biased_texture_y >> 8) * OVERLAY_PAGE_SIZE) +
                         (u8)texture_rect->height;
                textured->v3 = bottom_v;
                {
                    RECT *draw_rect;
                    u32 right_rect_height;
                    draw_rect = &player_overlay_draw_rect;
                    quad_x = draw_rect->x;
                    rect_y = draw_rect->y;
                    shift_page_y = page_index;
                    if (shift_page_y != 0) {
                        rect_y -= OVERLAY_BUFFER_HEIGHT;
                    }
                    SET_OVERLAY_RECT(textured, quad_x, rect_y, draw_rect->w, draw_rect->h);
                    AddPrim(&CUR_CTX->orderTag[OVERLAY_OT_SLOT], textured);
                    flat = CUR_CTX->packetCursor;
                    CUR_CTX->packetCursor = flat + 1;
                    flat->green = flat->red = 0x40;
                    flat->blue = 0xC0;
                    SetPolyF4(flat);
                    SetSemiTrans(flat, GPU_SEMITRANS_OFF);
                    flat->x0 = quad_x;
                    draw_rect_height = (u16)draw_rect->h;
                    flat->y0 = rect_y + draw_rect_height - overlay_height;
                    flat->x1 = quad_x + draw_rect->w;
                    right_rect_height = (u16)draw_rect->h;
                    flat->x2 = quad_x;
                    flat->y1 = rect_y + right_rect_height - overlay_height;
                    draw_rect_height = (u16)draw_rect->h;
                    flat->y2 = rect_y + draw_rect_height;
                    flat->x3 = quad_x + draw_rect->w;
                    draw_rect_height = (u16)draw_rect->h;
                    flat->y3 = rect_y + draw_rect_height;
                    AddPrim(&CUR_CTX->orderTag[OVERLAY_OT_SLOT], flat);
                    flat = CUR_CTX->packetCursor;
                    CUR_CTX->packetCursor = flat + 1;
                    flat->red = flat->green = flat->blue = 0;
                    SetPolyF4(flat);
                    SetSemiTrans(flat, GPU_SEMITRANS_OFF);
                    SET_OVERLAY_RECT(flat, quad_x, rect_y, draw_rect->w, draw_rect->h);
                    AddPrim(&CUR_CTX->orderTag[OVERLAY_OT_SLOT], flat);
                    QUEUE_OVERLAY_AREA(state_packet, CUR_CTX, draw_rect);
                }

                /* Build the source image for the textured quad. */
                draw_entry = &reference_tile_object;
                quad_x = texture_rect->x;
                texture_top = texture_rect->y;
                saved_flags = draw_entry->flags;
                saved_tpage_abr = draw_entry->tpage_abr;
                if (shift_page_y != 0) {
                    texture_top -= OVERLAY_BUFFER_HEIGHT;
                }
                draw_x = quad_x + OVERLAY_ORIGIN_X;
                draw_y = texture_top + OVERLAY_ORIGIN_Y;
                draw_overlay_pass(draw_entry, draw_x, draw_y, BLEND_SUBTRACT);
                draw_overlay_pass(draw_entry, draw_x, draw_y, BLEND_ADD);
                draw_ctx = CUR_CTX;
                draw_entry->flags = saved_flags;
                draw_entry->tpage_abr = saved_tpage_abr;
                QUEUE_OVERLAY_PRIORITY(state_packet, draw_ctx, CUR_CTX, 0);
                flat = CUR_CTX->packetCursor;
                CUR_CTX->packetCursor = flat + 1;
                flat->red = flat->green = flat->blue = COLOR_CHANNEL_MAX;
                SetPolyF4(flat);
                SetSemiTrans(flat, GPU_SEMITRANS_OFF);
                SET_OVERLAY_RECT(flat, quad_x, texture_top,
                    texture_rect->width, texture_rect->height);
                AddPrim(&CUR_CTX->orderTag[OVERLAY_OT_SLOT], flat);
                QUEUE_OVERLAY_PRIORITY(state_packet, CUR_CTX, CUR_CTX, 1);
                QUEUE_OVERLAY_AREA(state_packet, CUR_CTX, texture_rect);
                return 0;
            }
        }
        scratch_control = SPRITE_SCRATCH;
        scratch_control->vertex_y_offset = 0;
        project_sprite_commands(&town_player_record, coord, player_sprite, (depth_bias + town_overlay_depth_bias));
        return 0;
    }
    return 0;
}
