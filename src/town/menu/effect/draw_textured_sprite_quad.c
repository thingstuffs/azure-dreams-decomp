#include "shared/gpu_packets.h"
#include "town/menu/motion.h"
#include "town/menu/textured_sprite_quad_packets.h"
#include "common.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "sdk/libgpu_types.h"
#include "shared/game_work.h"
#include "engine/graphics/sprite_scratch.h"
#include "town/menu/line_effects.h"

#include "town/menu.h"
#include "town/menu/effect.h"

/* Project and enqueue a textured sprite quad with a translucent overlay. */
void draw_textured_sprite_quad(DoorTransitionEffect *effect, struct ObjectPosition *position) {
    GpuContext *state;
    s32 texture_x;
    s32 left_u;
    s16 page_x;
    s32 right_u;
    s32 source_y;
    s32 top_v;
    s32 bottom_v;
    s16 quad_y;
    s16 left_x;
    s16 right_x;
    RECT texture_window;
    u16 texture_page;
    s32 texture_y;
    s32 height;
    s16 top_z;
    GpuContext *render_state;
    POLY_FT4 *textured_quad;
    FlatOverlayQuadPacket *overlay_quad;
    DR_MODE *draw_mode;
    s32 *screen_xy0;
    s32 *screen_xy1;
    s32 *screen_xy2;
    s32 *screen_xy3;
    void *depth_cue;
    void *transform_flags;
    void *vertex2;
    void *vertex3;
    POLY_FT4 *quad_packet;
    SpriteLinkedScratch *scratch;

    texture_window.x = texture_window.y = 0;
    texture_window.w = 0x80;
    texture_window.h = 0x80;

    state = g_game_work.draw_buffer;

    textured_quad = state->packetCursor;
    quad_packet = textured_quad;
    state->packetCursor = textured_quad + 1;
    /* BYTES: colour and code are stored as one word; separate members give four byte stores. */
    *(s32 *)&textured_quad->r0 = COLOR_NEUTRAL;
    SetPolyFT4(quad_packet);

    texture_page = GetTPage(TEXTURE_8BIT, BLEND_RATE_HALF,
        effect->texture_x & 0xFF80, effect->texture_y);
    textured_quad->tpage = texture_page;
    textured_quad->clut = GetClut(0, 0x1EF);

    texture_x = effect->texture_x;
    scratch = LINKED_SPRITE_SCRATCH;
    left_u = (s16)(texture_x % 0x80);
    left_u /= 2;
    textured_quad->u0 = textured_quad->u2 = left_u;

    texture_x = effect->texture_x;
    page_x = texture_x % 0x80;
    right_u = (page_x / 2) + (effect->texture_width & 0xFF);
    textured_quad->u1 = textured_quad->u3 = right_u;

    source_y = effect->texture_y;
    top_v = source_y % 0x100;
    textured_quad->v0 = textured_quad->v1 = top_v;

    texture_y = effect->texture_y;

    bottom_v = (texture_y % 0x100) + (effect->texture_height & 0xFF);
    textured_quad->v2 = textured_quad->v3 = bottom_v;

    copy_moving_position_to_menu_point(&scratch->vertices[0], &position->x);
    copy_moving_position_to_menu_point(&scratch->vertices[1], &position->x);
    copy_moving_position_to_menu_point(&scratch->vertices[2], &position->x);
    copy_menu_point(&scratch->vertices[3], &scratch->vertices[0]);

    screen_xy0 = &scratch->screen[0].word;
    screen_xy1 = &scratch->screen[1].word;
    screen_xy2 = &scratch->screen[2].word;
    screen_xy3 = &scratch->screen[3].word;
    depth_cue = &scratch->depth_cue;
    transform_flags = &scratch->gte_flag;

    quad_y = scratch->vertices[3].vy - 0x30;
    vertex2 = &scratch->vertices[2];
    scratch->vertices[0].vy = scratch->vertices[1].vy = scratch->vertices[2].vy =
        scratch->vertices[3].vy = quad_y;

    left_x = scratch->vertices[0].vx - effect->half_width;
    scratch->vertices[0].vx = left_x;
    scratch->vertices[2].vx = left_x;

    right_x = scratch->vertices[1].vx + effect->half_width;
    vertex3 = &scratch->vertices[3];
    scratch->vertices[1].vx = right_x;
    scratch->vertices[3].vx = right_x;
    height = effect->half_height;
    top_z = scratch->vertices[0].vz - height * 2;
    scratch->vertices[0].vz = top_z;
    scratch->vertices[1].vz = top_z;
    scratch->ordering_depth = RotTransPers4(
        &scratch->vertices[0], &scratch->vertices[1],
        vertex2, vertex3,
        screen_xy0, screen_xy1, screen_xy2, screen_xy3, depth_cue, transform_flags) - 8;

    textured_quad->x0 = scratch->screen[0].point.x;
    textured_quad->y0 = scratch->screen[0].point.y;
    textured_quad->x1 = scratch->screen[1].point.x;
    textured_quad->y1 = scratch->screen[1].point.y;
    textured_quad->x2 = scratch->screen[2].point.x;
    textured_quad->y2 = scratch->screen[2].point.y;
    textured_quad->x3 = scratch->screen[3].point.x;
    textured_quad->y3 = scratch->screen[3].point.y;

    render_state = g_game_work.draw_buffer;
    overlay_quad = render_state->packetCursor;
    render_state->packetCursor = overlay_quad + 1;
    overlay_quad->red = effect->brightness;
    overlay_quad->green = effect->brightness;
    overlay_quad->blue = effect->brightness;
    SetPolyF4(overlay_quad);
    SetSemiTrans(overlay_quad, 1);
    overlay_quad->x0 = scratch->screen[0].point.x;
    overlay_quad->y0 = scratch->screen[0].point.y;
    overlay_quad->x1 = scratch->screen[1].point.x;
    overlay_quad->y1 = scratch->screen[1].point.y;
    overlay_quad->x2 = scratch->screen[2].point.x;
    overlay_quad->y2 = scratch->screen[2].point.y;
    overlay_quad->x3 = scratch->screen[3].point.x;
    overlay_quad->y3 = scratch->screen[3].point.y;

    render_state = g_game_work.draw_buffer;
    scratch->ordering_table = &render_state->orderTag[GPU_ORDER_DEPTH_BASE];
    draw_mode = render_state->packetCursor;
    render_state->packetCursor = draw_mode + 1;
    SetDrawMode(draw_mode, 1, 0, texture_page, &sprite_quad_overlay_texture_window);
    AddPrim(&scratch->ordering_table[scratch->ordering_depth], draw_mode);
    AddPrim(&scratch->ordering_table[scratch->ordering_depth], overlay_quad);

    render_state = g_game_work.draw_buffer;
    draw_mode = render_state->packetCursor;
    render_state->packetCursor = draw_mode + 1;
    SetDrawMode(draw_mode, 1, 0,
        GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0x140, 0), 0);
    AddPrim(&scratch->ordering_table[scratch->ordering_depth], draw_mode);
    AddPrim(&scratch->ordering_table[scratch->ordering_depth], textured_quad);

    render_state = g_game_work.draw_buffer;
    draw_mode = render_state->packetCursor;
    render_state->packetCursor = draw_mode + 1;
    SetDrawMode(draw_mode, 1, 0, texture_page, &texture_window);
    AddPrim(&scratch->ordering_table[scratch->ordering_depth], draw_mode);
}
