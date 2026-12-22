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



/* Swaps draw buffers on a new video field, advances the CD-wait path and draws four trail layers. */
void render_cd_wait_animation_on_new_field(void)
{
    GpuContext **draw_buffer = &g_game_work.draw_buffer;

    if ((runtime_dispatch_state.status_flags & 3) == 1) {
        u8 field_id = (u8)((u32)VSync(1) >> 8);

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
            s32 layer;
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
                scene_sprite_fade_ticks = 8;
            }

            layer = 63;
            y_history = scene_sprite_y_history;
            y_dst = y_history + 63;
            y_src = y_history + 62;
            x_history = scene_sprite_x_history;
            x_dst = x_history + 63;
            x_src = x_history + 62;

            do {
                *x_dst = *x_src;
                x_src--;
                layer--;
                *y_dst = *y_src;
                y_src--;
                x_dst--;
                y_dst--;
            } while (layer > 0);

            layer = 3;
            trig_value = rcos(scene_sprite_wave_tick * 80);
            x_head = scene_sprite_x_history;
            wave_offset = trig_value >> 7;
            center_offset = shift10(trig_value) + 0x100;
            *x_head = (s16)(wave_offset + center_offset);

            trig_value = rsin(scene_sprite_wave_tick * 80);
            y_head = scene_sprite_y_history;
            wave_offset = trig_value >> 7;
            trail_center = shift10(trig_value) + 0xB0;
            *y_head = (s16)(wave_offset + trail_center);

            draw_sprite_list();
            for (; layer >= 0; layer--) {
                draw_cd_wait_sprite_trail(layer);
            }

            if (scene_sprite_fade_ticks != 0) {
                scene_sprite_fade_ticks--;
            }
            DrawSync(0);
            scene_sprite_wave_tick++;
        }
    }
}

/* Draws fourteen pulsing glyphs along the saved CD-wait path, interpolated for the requested trail layer. */
void draw_cd_wait_sprite_trail(s32 blend_step)
{
    SpriteQuadScratch *scratch;
    POLY_FT4 *packet;
    u8 *sprite_uv;
    POLY_FT4 *quad;
    u8 *sprite_base;
    s32 sprite_index;
    u8 sprite_key[2];
    GpuContext **render_state;
    s32 uv_start;
    s32 uv_size;
    s32 path_index;
    s32 shade;
    s32 colour;
    long glyph_address;

    scratch = SPRITE_SCRATCH;
    render_state = &g_game_work.draw_buffer;

    if (scene_sprite_list_initialized == 0) {
        SpritePartTexture *sprite_slot;
        s32 origin_offset;
        SpritePartTexture *glyph;
        u8 *sprite_ids;
        sprite_index = 0;
        sprite_ids = scene_sprite_glyph_ids;
        origin_offset = -4;
        sprite_slot = scene_sprite_object_storage;
        scene_sprite_list_initialized++;
        sprite_key[1] = 0;
        do {
            sprite_key[0] = *(u8 *)(sprite_index + (unsigned long)sprite_ids);
            glyph_address = (long)build_positioned_text_glyphs(sprite_slot, sprite_key, 0);
            glyph = (SpritePartTexture *)glyph_address;
            glyph->offset_x = glyph->offset_y = origin_offset;
            if (sprite_index == 0) {
                scene_sprite_list_base = glyph;
            }
            sprite_index++;
            sprite_slot++;
        } while (sprite_index < 0xE);
    }

    quad = render_state[0]->packetCursor;
    scratch->translation.vz = 0;
    scratch->vertices[3].vz = 0;
    scratch->vertices[0].vz = scratch->vertices[1].vz = scratch->vertices[2].vz = 0;
    PushMatrix();
    glyph_address = (long)scene_sprite_list_base;
    sprite_base = ((u8 *)glyph_address) + 4;
    scratch->rotation.vz = scratch->rotation.vy = scratch->rotation.vx = 0;
    packet = quad;

    for (sprite_index = 0; sprite_index < 0xE; sprite_index++) {
        s16 edge_x;
        s16 edge_y;

        sprite_uv = sprite_base + sprite_index * 12;
        path_index = sprite_index * 2;
        scratch->translation.vx = scene_sprite_x_history[path_index] +
            (scene_sprite_x_history[path_index + 2] - scene_sprite_x_history[path_index]) * blend_step / 8;
        scratch->translation.vy = scene_sprite_y_history[path_index] +
            (scene_sprite_y_history[path_index + 2] - scene_sprite_y_history[path_index]) * blend_step / 8;
        TransMatrix(&scratch->matrix_50, &scratch->translation);
        RotMatrix(&scratch->rotation, &scratch->matrix_50);
        SetRotMatrix(&scratch->matrix_50);
        SetTransMatrix(&scratch->matrix_50);

        uv_start = sprite_uv[4];
        scratch->uv_u_start = uv_start;
        uv_size = sprite_uv[6];
        scratch->uv_u_extent = uv_size;
        if (uv_start + uv_size >= 0x100) {
            scratch->uv_u_extent = uv_size - 1;
        }
        uv_start = sprite_uv[5];
        scratch->uv_v_start = uv_start;
        uv_size = sprite_uv[7];
        scratch->uv_v_extent = uv_size;
        if (uv_start + uv_size >= 0x100) {
            scratch->uv_v_extent = uv_size - 1;
        }

        edge_x = (s8)sprite_uv[-2];
        scratch->vertices[0].vx = scratch->vertices[2].vx = edge_x;
        edge_x += scratch->uv_u_extent;
        scratch->vertices[1].vx = scratch->vertices[3].vx = edge_x;
        edge_y = (s8)sprite_uv[-1];
        scratch->vertices[0].vy = scratch->vertices[1].vy = edge_y;
        edge_y += scratch->uv_v_extent;
        scratch->vertices[2].vy = scratch->vertices[3].vy = edge_y;

        RotTransSV(&scratch->vertices[0], (SVECTOR *)&quad->x0, &scratch->gte_flag);
        RotTransSV(&scratch->vertices[1], (SVECTOR *)&quad->x1, &scratch->gte_flag);
        RotTransSV(&scratch->vertices[2], (SVECTOR *)&quad->x2, &scratch->gte_flag);
        RotTransSV(&scratch->vertices[3], (SVECTOR *)&quad->x3, &scratch->gte_flag);

        scratch->uv_u_extent += scratch->uv_u_start;
        scratch->uv_v_extent += scratch->uv_v_start;
        scratch->uv_v_extent <<= 8;
        scratch->uv_v_start <<= 8;

        /* BYTES: shifted +4 sprite_uv cursor preserves loop address calculation. */
        packet->clut = *(u16 *)(sprite_uv + 2);
        /* BYTES: The packed UV pair is stored together. Separate members generate two byte stores. */
        *(u16 *)&packet->u0 = scratch->uv_v_start + scratch->uv_u_start;
        /* BYTES: The packed UV pair is stored together. Separate members generate two byte stores. */
        *(u16 *)&packet->u1 = scratch->uv_v_start + scratch->uv_u_extent;
        /* BYTES: shifted +4 sprite_uv cursor preserves loop address calculation. */
        packet->tpage = *(u16 *)sprite_uv;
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
            u8 bottom_v = packet->v3; packet->v3 += 0xFF;
            packet->v2 = bottom_v;
        }
        setlen(packet, 9);
        packet->code = 0x2C;

        shade = ((rsin((scene_sprite_wave_tick << 8) + (sprite_index << 6)) >> 6) + 0x80) >> (blend_step / 2);
        packet->r0 = shade;
        colour = 0;
        if (scene_sprite_fade_ticks == 0) {
            colour = shade;
        }
        packet->g0 = packet->b0 = colour;
        packet->code |= 2;
        DrawPrim(quad++);
        packet++;
    }

    PopMatrix();
    render_state[0]->packetCursor = quad;
}
s16 scene_sprite_wave_tick = 0;
u16 scene_sprite_cached_mode = 0;
u16 scene_sprite_fade_ticks = 0;
u8 scene_sprite_last_field = 0;
s16 scene_sprite_list_initialized = 0;
SpritePartTexture *scene_sprite_list_base = 0;
