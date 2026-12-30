/* CD-wait glyph animation, saved trail positions and video-field draw-buffer updates. */
#include "shared/sprite_part_command.h"
#include "engine/scene/gp_shared_slots.h"
#include "engine/scene.h"
#include "engine/text.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "sdk/libetc.h"
#include "shared/gpu_packets.h"
#include "shared/game_work.h"
#include "sdk/libgpu_packets.h"
#include "engine/graphics/sprite_scratch.h"
#include "slus/display_commands.h"

#define CD_WAIT_GLYPHS 0xE

/* Swaps draw buffers on a new video field, advances the CD-wait path and draws four trail layers. */
void draw_cd_wait_animation_on_new_field(void) {
    GpuContext **draw_buffer = &g_game_work.draw_buffer;

    if ((runtime_dispatch_state.status_flags & (SCENE_IS_LOADING | SCENE_LOADING_STILL)) == SCENE_IS_LOADING) {
        u8 field_id = (u32)VSync(VSYNC_QUERY_ELAPSED) >> 8;

        if (field_id != scene_sprite_last_field) {
            s16 *y_history;
            s16 *y_dst;
            s16 *y_src;
            s16 *x_history;
            s16 *x_dst;
            s16 *x_src;
            s16 *x_head;
            s16 *y_head;
            s32 trail_center;
            GpuContext *next_buffer;
            s32 copies_or_layer;
            s32 trig_value;
            s32 wave_offset;
            s32 center_offset;

            scene_sprite_last_field = field_id;
            PutDispEnv(&g_game_work.draw_buffer->disp);
            PutDrawEnv(&(*draw_buffer)->draw);

            next_buffer = upper_draw_context;
            if (*draw_buffer == upper_draw_context) {
                next_buffer++;
            }
            g_game_work.draw_buffer = next_buffer;
            next_buffer->packetCursor = next_buffer->packets;

            if (scene_sprite_cached_mode != scene_sprite_mode_word[0]) {
                scene_sprite_cached_mode = scene_sprite_mode_word[0];
                scene_sprite_red_flash_ticks = 8;
            }

            copies_or_layer = 63;
            y_history = scene_sprite_y_history;
            y_dst = y_history + 63;
            y_src = y_history + 62;
            x_history = scene_sprite_x_history;
            x_dst = x_history + 63;
            x_src = x_history + 62;

            do {
                *x_dst = *x_src;
                x_src--;
                copies_or_layer--;
                *y_dst = *y_src;
                y_src--;
                x_dst--;
                y_dst--;
            } while (copies_or_layer > 0);

            copies_or_layer = 3;
            trig_value = rcos(scene_sprite_wave_tick * 80);
            x_head = scene_sprite_x_history;
            wave_offset = trig_value >> 7;
            center_offset = shift10(trig_value) + 0x100;
            *x_head = wave_offset + center_offset;

            trig_value = rsin(scene_sprite_wave_tick * 80);
            y_head = scene_sprite_y_history;
            wave_offset = trig_value >> 7;
            trail_center = shift10(trig_value) + 0xB0;
            *y_head = wave_offset + trail_center;

            draw_sprite_list();
            for (; copies_or_layer >= 0; copies_or_layer--) {
                draw_cd_wait_sprite_trail(copies_or_layer);
            }

            if (scene_sprite_red_flash_ticks != 0) {
                scene_sprite_red_flash_ticks--;
            }
            DrawSync(GPU_SYNC_WAIT);
            scene_sprite_wave_tick++;
        }
    }
}

/* Draws fourteen pulsing glyphs along the saved CD-wait path, interpolated for the requested trail layer. */
void draw_cd_wait_sprite_trail(s32 blend_step) {
    SpriteQuadScratch *scratch;
    POLY_FT4 *packet;
    POLY_FT4 *quad;
    s32 sprite_index;
    u8 sprite_key[2];
    GpuContext **render_state;
    s32 path_index;
    s32 shade;
    s32 colour;
    SpritePartTexture *glyph;

    scratch = SPRITE_SCRATCH;
    render_state = &g_game_work.draw_buffer;

    if (scene_sprite_list_initialized == 0) {
        sprite_index = 0;
        scene_sprite_list_initialized++;
        sprite_key[1] = 0;
        do {
            sprite_key[0] = scene_sprite_glyph_ids[sprite_index];
            glyph =
                &build_positioned_text_glyphs(&scene_sprite_object_storage[sprite_index], sprite_key, GLYPH_BASE_STYLE)
                     ->part;
            glyph->offset_x = glyph->offset_y = -4;
            if (sprite_index == 0) {
                scene_sprite_list_base = glyph;
            }
            sprite_index++;
        } while (sprite_index < CD_WAIT_GLYPHS);
    }

    quad = render_state[0]->packetCursor;
    scratch->translation.vz = 0;
    scratch->vertices[3].vz = 0;
    scratch->vertices[0].vz = scratch->vertices[1].vz = scratch->vertices[2].vz = 0;
    PushMatrix();
    glyph = scene_sprite_list_base;
    scratch->rotation.vector.vz = scratch->rotation.vector.vy = scratch->rotation.vector.vx = 0;
    packet = quad;

    for (sprite_index = 0; sprite_index < CD_WAIT_GLYPHS; sprite_index++) {
        s16 edge_x;
        s16 edge_y;

        path_index = sprite_index * 2;
        scratch->translation.vx =
            scene_sprite_x_history[path_index] +
            (scene_sprite_x_history[path_index + 2] - scene_sprite_x_history[path_index]) * blend_step / 8;
        scratch->translation.vy =
            scene_sprite_y_history[path_index] +
            (scene_sprite_y_history[path_index + 2] - scene_sprite_y_history[path_index]) * blend_step / 8;
        TransMatrix(&scratch->matrix_50, &scratch->translation);
        RotMatrix(&scratch->rotation.vector, &scratch->matrix_50);
        SetRotMatrix(&scratch->matrix_50);
        SetTransMatrix(&scratch->matrix_50);

        scratch->uv_u_start = glyph->rect.u0;
        scratch->uv_u_extent = glyph->rect.width;
        if (scratch->uv_u_start + scratch->uv_u_extent >= SPRITE_UV_OVERFLOW_BIT) {
            scratch->uv_u_extent--;
        }
        scratch->uv_v_start = glyph->rect.v0;
        scratch->uv_v_extent = glyph->rect.height;
        if (scratch->uv_v_start + scratch->uv_v_extent >= SPRITE_UV_OVERFLOW_BIT) {
            scratch->uv_v_extent--;
        }

        edge_x = glyph->offset_x;
        scratch->vertices[0].vx = scratch->vertices[2].vx = edge_x;
        edge_x += scratch->uv_u_extent;
        scratch->vertices[1].vx = scratch->vertices[3].vx = edge_x;
        edge_y = glyph->offset_y;
        scratch->vertices[0].vy = scratch->vertices[1].vy = edge_y;
        edge_y += scratch->uv_v_extent;
        scratch->vertices[2].vy = scratch->vertices[3].vy = edge_y;

        RotTransSV(&scratch->vertices[0], (SVECTOR *)&quad->x0, &scratch->gte_flag);
        RotTransSV(&scratch->vertices[1], (SVECTOR *)&quad->x1, &scratch->gte_flag);
        RotTransSV(&scratch->vertices[2], (SVECTOR *)&quad->x2, &scratch->gte_flag);
        RotTransSV(&scratch->vertices[3], (SVECTOR *)&quad->x3, &scratch->gte_flag);

        scratch->uv_u_extent += scratch->uv_u_start;
        scratch->uv_v_extent += scratch->uv_v_start;
        scratch->uv_v_extent <<= SPRITE_UV_COMPONENT_BITS;
        scratch->uv_v_start <<= SPRITE_UV_COMPONENT_BITS;

        packet->clut = glyph->clut;
        /* BYTES: The packed UV pair is stored together. Separate members generate two byte stores. */
        *(u16 *)&packet->u0 = scratch->uv_v_start + scratch->uv_u_start;
        /* BYTES: The packed UV pair is stored together. Separate members generate two byte stores. */
        *(u16 *)&packet->u1 = scratch->uv_v_start + scratch->uv_u_extent;
        packet->tpage = glyph->tpage;
        /* BYTES: The packed UV pair is stored together. Separate members generate two byte stores. */
        *(u16 *)&packet->u2 = scratch->uv_v_extent + scratch->uv_u_start;
        /* BYTES: The packed UV pair is stored together. Separate members generate two byte stores. */
        *(u16 *)&packet->u3 = scratch->uv_v_extent + scratch->uv_u_extent;

        if (packet->x0 > packet->x3) {
            u8 right_u = packet->u3;
            packet->u3 = right_u + 0xFF;
            packet->u1 = right_u;
        }
        if (packet->y0 > packet->y3) {
            u8 bottom_v = packet->v3;
            packet->v3 += 0xFF;
            packet->v2 = bottom_v;
        }
        setlen(packet, GPU_POLY_FT4_LENGTH);
        packet->color.c.cd = GPU_POLY_FT4;

        shade = ((rsin((scene_sprite_wave_tick << 8) + (sprite_index << 6)) >> 6) + COLOR_NEUTRAL_LEVEL) >>
                (blend_step / 2);
        packet->color.c.r = shade;
        colour = 0;
        if (scene_sprite_red_flash_ticks == 0) {
            colour = shade;
        }
        packet->color.c.g = packet->color.c.b = colour;
        packet->color.c.cd |= GPU_CODE_SEMI_TRANS;
        DrawPrim(quad++);
        packet++;
        glyph++;
    }

    PopMatrix();
    render_state[0]->packetCursor = quad;
}
s16 scene_sprite_wave_tick = 0;
u16 scene_sprite_cached_mode = 0;
u16 scene_sprite_red_flash_ticks = 0;
u8 scene_sprite_last_field = 0;
s16 scene_sprite_list_initialized = 0;
SpritePartTexture *scene_sprite_list_base = NULL;
