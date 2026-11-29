#include "shared/gpu_packets.h"
#include "engine/graphics/sprite_scratch.h"
#include "dungeon/level/floor_flags.h"
#ifdef PERMUTER_PARSER
#define GEOM_SIDE_EFFECTS() (*(GeomSideEffects *)0)
#else
#define GEOM_SIDE_EFFECTS() (GeomSideEffects){}
#endif
/* cfail-repair: tf7-phase1-cache-v3 */
#include "common.h"
#include "slus/data.h"
#include "shared/game_work.h"
#include "shared/dungeon_floor.h"

#include "m2c_compat.h"
#include "slus.h"
#include "dungeon/level.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "shared/sprite_part_command.h"

s32 CompMatrix(void *, void *, void *); /* extern */
void ReadRotMatrix(void *);
s32 ScaleMatrix(void *, void *);              /* extern */
s32 SetRotMatrix(void *);                   /* extern */
s32 SetTransMatrix(void *);                   /* extern */
s32 RotTransPers(void *, s32 *, s32 *, s32 *);
typedef struct GeomSideEffects {
} GeomSideEffects;
u32 RotAverage4(void *, void *, void *, void *, void *, void *, void *, void *, void *, void *, GeomSideEffects);
s32 RotTransPers4(void *, void *, void *, void *, void *, void *, void *, void *, void *, void *, GeomSideEffects);

s32 RotMatrix(void *, void *, ...);        /* extern */
extern u8 floor_objects[128];
typedef struct DebugEntry {
    u8 b0;
    u8 b1;
    u8 b2;
    u8 b3;
} DebugEntry;
extern u8 dungeon_floor_object_positions[1024];

/* Render active dungeon sprite parts and their ground shadows into the ordering table. */
s32 render_active_sprite_parts_and_shadows(void *unused_0, void *unused_1, SpriteFrameState *render_params)
{
    u8 saved_matrix[0x20];
    s32 entry_index;
    MATRIX *rotation_matrix;
    MATRIX *view_matrix;
    s32 *depth_cue;
    s32 *transform_flags;

    GameWork *game_base = &g_game_work;
    MATRIX *matrix_base;

    SpriteQuadScratch *scr;
    struct { u16 pitch; u16 yaw; u16 roll; } camera;

    s32 shadow_scale[3];
    u8 *entry_table;
    s32 world_x;
    s32 depth_or_height;
    u16 world_pos_x;
    u16 world_pos_y;
    u16 sprite_yaw;
    u16 view_yaw;
    s32 shadow_yaw;
    u8 world_x_byte;
    u8 world_y_byte;
    u8 sprite_x_byte;
    u8 sprite_y_byte;
    s16 world_corner_x;
    s32 world_corner_y;
    s16 sprite_corner_x;
    s32 sprite_corner_y;
    s32 texture_v;
    s32 scale_component;
    s32 texture_width;
    s32 texture_u;
    s32 texture_height;
    s32 height_scale;
    s32 texture_right;
    s32 texture_bottom;
    s32 texture_extent;
    s32 world_third_visible;
    s32 world_first_visible;
    s32 sprite_third_visible;
    s32 sprite_pair_visible;
    s32 world_second_visible;
    s32 world_fourth_visible;
    s32 world_triple_visible;
    s32 world_pair_visible;
    s32 sprite_triple_visible;
    s32 sprite_second_visible;
    s32 sprite_fourth_visible;
    u16 corner_y_or_height;
    u16 pitch_bits;
    s32 bottom_right_uv;

    u16 ground_height;
    u16 projected_y;
    s32 ground_height_shifted;
    u16 world_z;
    u16 world_y;
    u16 entry_height;
    u32 quad_depth;
    u32 sprite_depth;
    u32 sort_depth;
    u32 adjusted_depth;
    u8 texture_u_byte;
    u8 texture_v_byte;
    u8 texture_width_byte;
    u8 texture_height_byte;
    void *primitive_buffer;
    void *sprite_entry;
    POLY_FT4 *quad;
    SpritePartTexture *part_header;
    void *entry_flags;
    GpuContext *render_state;
    /* BYTES: Projection, UV and color transfers use packed packet words or pairs. */
    scr = SPRITE_SCRATCH;
    render_state = g_game_work.draw_buffer;
    primitive_buffer = render_state->packetCursor;
    scr->ordering_table = &render_state->orderTag[GPU_ORDER_DEPTH_BASE];
    scr->vertices[3].vz = 0;
    scr->vertices[2].vz = 0;
    scr->vertices[1].vz = 0;
    scr->vertices[0].vz = 0;
    camera.pitch = ((u16)(game_base->view.camera_rotation.parts.camera_rotation_x));
    camera.yaw = ((u16)(game_base->view.camera_rotation.parts.camera_rotation_y));
    camera.roll = ((u16)(game_base->view.camera_rotation.parts.viewAngle));
    scr->packet_cursor = primitive_buffer;
    ReadRotMatrix(saved_matrix);
    entry_index = 0;
    rotation_matrix = &scr->matrix_D0;
    view_matrix = &scr->matrix_50;
    depth_cue = &scr->depth_cue;
    transform_flags = &scr->gte_flag;
    matrix_base = (&sprite_projection_matrix);
    do {
    entry_table = (u8 *) (&floor_objects);

    entry_flags =  ((entry_index * 4) + entry_table);
    if ((((!((*((u8 *) (((s8 *) entry_flags) + 3))) & 0x80)) || (dungeon_floor_flags & FLOOR_TRAPS_VISIBLE))
         && ((*((u8 *) (((s8 *) entry_flags) + 1))) != 0)) && ((*((u8 *) (((s8 *) entry_flags) + 0))) != 0)) {
        u8 *frame_table;
        frame_table = &dungeon_floor_object_positions;
        sprite_entry = (entry_index * 0x18) + frame_table;
        if ((*((u16 *) (((s8 *) sprite_entry) + 0x14))) & 0x40) {
            advance_sprite_animation_and_textures(sprite_entry);
        }
        scr->position.vx = (s16) (((*((u8 *) (((s8 *) sprite_entry) + 6))) << 6) + 0x20);
        scr->position.vy = (u16) (((*((u8 *) (((s8 *) sprite_entry) + 7))) << 6) + 0x20);
        entry_height = *((u16 *) (((s8 *) sprite_entry) + 0x12));
        scr->position.vz = entry_height;
        /* Attachment commands are skipped, and every entry has the same texture stride. */
        part_header = *((SpritePartTexture **) (((s8 *) sprite_entry) + 8));
        *((u16 *) (((s8 *) sprite_entry) + 0x10)) = entry_height;
        if (part_header != 0) {
            if ((*((u16 *) (((s8 *) sprite_entry) + 0x14))) & 0x100) {
                world_x = scr->position.vx;
                world_y = (u16)scr->position.vy;
                scr->input.vx = (s32) 0x2000;
                scr->input.vy = (s32) 0x2000;
                scr->input.vz = (s32) 0x2000;
                world_z = (u16)scr->position.vz;
                scr->angles.vx = 0;
                scr->angles.vy = 0U;
                scr->angles.vz = 0;
                scr->matrix_D0.t[0] = (s32) world_x;
                scr->matrix_D0.t[1] = (s32) ((s16) world_y);
                scr->matrix_D0.t[2] = (s32) ((s16) world_z);
                RotMatrix(&scr->angles, rotation_matrix, world_x);
                CompMatrix(&saved_matrix, rotation_matrix, view_matrix);
                ScaleMatrix(view_matrix, &scr->input);
                SetTransMatrix(view_matrix);
                SetRotMatrix(view_matrix);
                for (;;) {
                if (!(part_header->flags & 0x20)) {
                    texture_u_byte = part_header->u0;
                    scr->uv_u_start = texture_u_byte;
                    texture_width_byte = part_header->width;
                    scr->uv_u_extent = texture_width_byte;
                    if ((texture_u_byte + texture_width_byte) >= 0x100) {
                        scr->uv_u_extent = texture_width_byte - 1;
                    }
                    texture_v_byte = part_header->v0;
                    scr->uv_v_start = texture_v_byte;
                    texture_height_byte = part_header->height;
                    scr->uv_v_extent = texture_height_byte;
                    if ((texture_v_byte + texture_height_byte) >= 0x100) {
                        scr->uv_v_extent = texture_height_byte - 1;
                    }
                    {
                        world_x_byte = part_header->offset_x;
                        world_corner_x = (s8) world_x_byte;
                        quad = scr->packet_cursor;
                        scr->vertices[2].vx = world_corner_x;
                        scr->vertices[0].vx = world_corner_x;
                        world_corner_x += scr->uv_u_extent;
                        scr->vertices[3].vx = world_corner_x;
                        scr->vertices[1].vx = world_corner_x;
                        world_y_byte = part_header->offset_y;
                        scr->packet_cursor = quad + 1;
                        quad_depth = RotAverage4(&scr->vertices[0], &scr->vertices[1], &scr->vertices[2],
                            &scr->vertices[3], (s32 *)&quad->x0, (s32 *)&quad->x1, (s32 *)&quad->x2, (s32 *)&quad->x3,
                            depth_cue, transform_flags,
                            (world_corner_y = (s8) world_y_byte, scr->vertices[1].vy = world_corner_y,
                             scr->vertices[0].vy = world_corner_y,
                             world_corner_y += (u16)scr->uv_v_extent, scr->vertices[3].vy =
                             world_corner_y, scr->vertices[2].vy = world_corner_y, *((GeomSideEffects *) 0)));
                        scr->sort_depth = quad_depth;
                    }
                    if (quad_depth < 0x1E0U) {
                        world_first_visible = 0;
                        if (((u32) ((((u16)quad->x0) + 0x20) & 0xFFFF)) < 0x181U) {
                            u16 visibility_y = (u16) (((u16)quad->y0) + 0x20);
                            world_first_visible = visibility_y < 0x121U;
                        }
                        world_second_visible = 0;
                        if (((u32) ((((u16)quad->x1) + 0x20) & 0xFFFF)) < 0x181U) {
                            u16 visibility_y = (u16) (((u16)quad->y1) + 0x20);
                            world_second_visible = visibility_y < 0x121U;
                        }
                        world_third_visible = 0;
                        world_pair_visible = world_first_visible | world_second_visible;
                        if (((u32) ((((u16)quad->x2) + 0x20) & 0xFFFF)) < 0x181U) {
                            u16 visibility_y = (u16) (((u16)quad->y2) + 0x20);
                            world_third_visible = visibility_y < 0x121U;
                        }
                        world_fourth_visible = 0;
                        world_triple_visible = world_pair_visible | world_third_visible;
                        if (((u32) ((((u16)quad->x3) + 0x20) & 0xFFFF)) < 0x181U) {
                            u16 visibility_y = (u16) (((u16)quad->y3) + 0x20);
                            world_fourth_visible = visibility_y < 0x121U;
                        }
                        if ((world_triple_visible | world_fourth_visible) != 0) {
                            texture_width = scr->uv_u_extent;
                            texture_u = scr->uv_u_start;
                            texture_height = scr->uv_v_extent;
                            texture_v = scr->uv_v_start;
                            scr->uv_u_extent = texture_width + texture_u;
                            scr->uv_v_extent = texture_height + texture_v;
                            scr->uv_v_start <<= 8;
                            scr->uv_v_extent <<= 8;
                            quad->clut = part_header->clut;
                            *(s16 *)&quad->u0 = (s16) ((scr->uv_v_start)
                                + (scr->uv_u_start));
                            *(s16 *)&quad->u1 = (s16) ((scr->uv_v_start)
                                + (scr->uv_u_extent));
                            quad->tpage = part_header->tpage;
                            *(s16 *)&quad->u2 = (s16) ((scr->uv_v_extent)
                                + (scr->uv_u_start));
                            *(s16 *)&quad->u3 = (s16) ((scr->uv_v_extent)
                                + (scr->uv_u_extent));

                            *(s32 *)&quad->r0 = render_params->color.word;
                            SetPolyFT4(quad);
                            quad->code = (u8) ((quad->code) | 2);
                            AddPrim(scr->ordering_table + scr->sort_depth, quad);
                        }
                    }
                }

                if ((s8) part_header->flags < 0) {
                    break;
                }
                part_header = part_header + 1;
                }
            } else {
            scr->matrix_D0.t[0] = 0;
            scr->matrix_D0.t[1] = 0;
            scr->matrix_D0.t[2] = 0;
            sprite_depth = RotTransPers(&scr->position, (s32 *)&scr->screen_origin, &scr->depth_cue, &scr->gte_flag);
            scr->sort_depth = sprite_depth;
            sprite_depth <<= 2;
            matrix_base->t[2] = sprite_depth;
            sort_depth = scr->sort_depth;
            adjusted_depth = sort_depth - 4;
            scr->sort_depth = adjusted_depth;
            if (adjusted_depth >= 0x1E0U) {
                continue;
            }
            {
                scr->screen_origin.x = (u16) ((scr->screen_origin.x) - 0xA0);
                pitch_bits = camera.pitch;
                scr->screen_origin.y = (u16) ((scr->screen_origin.y) - 0x78);

                scr->angles.vx = (s16) (render_params->angle_x
                    + (((s32) (pitch_bits << 0x10)) >> 0x11));
                sprite_yaw = render_params->angle_z;
                view_yaw = camera.yaw;
                scr->angles.vz = (s16) ((((u16)(game_base->view.view_rotation_offset.parts.view_rotation_offset_z))) + (sprite_yaw
                    - view_yaw));

                scr->angles.vy = (u16) render_params->angle_y;
                RotMatrix(&scr->angles, rotation_matrix, view_yaw);
                CompMatrix(&sprite_projection_matrix, rotation_matrix, view_matrix);
                SetTransMatrix(view_matrix);
                SetRotMatrix(view_matrix);
                for (;;) {
                if (!(part_header->flags & 0x20)) {
                    scr->uv_u_start = part_header->u0;
                    scr->uv_v_start = part_header->v0;
                    scr->uv_u_extent = part_header->width;
                    scr->uv_v_extent = part_header->height;
                    sprite_x_byte = part_header->offset_x;
                    sprite_corner_x = (s8) sprite_x_byte;
                    scr->vertices[2].vx = sprite_corner_x;
                    scr->vertices[0].vx = sprite_corner_x;
                    sprite_corner_x += scr->uv_u_extent;
                    scr->vertices[3].vx = sprite_corner_x;
                    scr->vertices[1].vx = sprite_corner_x;
                    sprite_y_byte = part_header->offset_y;
                    RotTransPers4(&scr->vertices[0], &scr->vertices[1], &scr->vertices[2], &scr->vertices[3], (s32 *)&scr->projected_vertices[0],
                        (s32 *)&scr->projected_vertices[1], (s32 *)&scr->projected_vertices[2], (s32 *)&scr->projected_vertices[3], depth_cue, transform_flags,
                        (sprite_corner_y = (s8) sprite_y_byte, scr->vertices[1].vy = sprite_corner_y,
                         scr->vertices[0].vy = sprite_corner_y,
                         sprite_corner_y += (u16)scr->uv_v_extent, scr->vertices[3].vy =
                         sprite_corner_y, scr->vertices[2].vy = sprite_corner_y, *((GeomSideEffects *) 0)));
                    quad = scr->packet_cursor;
                    scr->packet_cursor = quad + 1;
                    quad->x0 = (u16) (((s32) (scr->projected_vertices[0].x))
                        + ((s32) (scr->screen_origin.x)));
                    quad->y0 = (u16) (((s32) (scr->projected_vertices[0].y))
                        + ((s32) (scr->screen_origin.y)));
                    quad->x1 = (u16) (((s32) (scr->projected_vertices[1].x))
                        + ((s32) (scr->screen_origin.x)));
                    quad->y1 = (u16) (((s32) (scr->projected_vertices[1].y))
                        + ((s32) (scr->screen_origin.y)));
                    quad->x2 = (u16) (((s32) (scr->projected_vertices[2].x))
                        + ((s32) (scr->screen_origin.x)));
                    quad->y2 = (u16) (((s32) (scr->projected_vertices[2].y))
                        + ((s32) (scr->screen_origin.y)));
                    sprite_pair_visible = 0;
                    quad->x3 = (u16) (((s32) (scr->projected_vertices[3].x))
                        + ((s32) (scr->screen_origin.x)));
                    corner_y_or_height = (u16) (((s32) (scr->projected_vertices[3].y)) + ((s32) (scr->screen_origin.y)));
                    quad->y3 = corner_y_or_height;
                    if (((u32) ((((u16)quad->x0) + 0x20) & 0xFFFF)) < 0x181U) {
                        u16 visibility_y = (u16) (((u16)quad->y0) + 0x20);
                        sprite_pair_visible = visibility_y < 0x121U;
                    }
                    sprite_second_visible = 0;
                    if (((u32) ((((u16)quad->x1) + 0x20) & 0xFFFF)) < 0x181U) {
                        u16 visibility_y = (u16) (((u16)quad->y1) + 0x20);
                        sprite_second_visible = visibility_y < 0x121U;
                    }
                    sprite_third_visible = 0;
                    sprite_pair_visible |= sprite_second_visible;
                    if (((u32) ((((u16)quad->x2) + 0x20) & 0xFFFF)) < 0x181U) {
                        u16 visibility_y = (u16) (((u16)quad->y2) + 0x20);
                        sprite_third_visible = visibility_y < 0x121U;
                    }
                    sprite_fourth_visible = 0;
                    sprite_triple_visible = sprite_pair_visible | sprite_third_visible;
                    if (((u32) ((((u16)quad->x3) + 0x20) & 0xFFFF)) < 0x181U) {
                        u16 visibility_y = (u16) (corner_y_or_height + 0x20);
                        sprite_fourth_visible = visibility_y < 0x121U;
                    }
                    if ((sprite_triple_visible | sprite_fourth_visible) != 0) {
                        ((GpuLinkTag *)&quad->tag)->len = 9;
                        texture_extent = ((s32) (scr->uv_u_extent)) - 1;
                        texture_right = texture_extent + ((s32) (scr->uv_u_start));
                        scr->uv_u_extent = texture_right;
                        if (texture_right & 0x100) {
                            scr->uv_u_extent = texture_right - 1;
                        }
                        texture_extent = ((s32) (scr->uv_v_extent)) - 1;
                        texture_bottom = texture_extent + ((s32) (scr->uv_v_start));
                        scr->uv_v_extent = texture_bottom;
                        if (texture_bottom & 0x100) {
                            scr->uv_v_extent = texture_bottom - 1;
                        }
                        scr->uv_v_start <<= 8;
                        scr->uv_v_extent <<= 8;
                        *(s16 *)&quad->u0 = (s16) ((scr->uv_v_start)
                            + (scr->uv_u_start));
                        quad->clut = part_header->clut;
                        *(s16 *)&quad->u1 = (s16) ((scr->uv_v_start)
                            + (scr->uv_u_extent));
                        quad->tpage = part_header->tpage;
                        *(s16 *)&quad->u2 = (s16) ((scr->uv_v_extent)
                            + (scr->uv_u_start));
                        bottom_right_uv = ((u16)scr->uv_v_extent) + ((u16)scr->uv_u_extent);
                        *(s16 *)&quad->u3 = (s16) bottom_right_uv;
                        if (quad->x0 > quad->x3) {
                            quad->u1 = (u8) ((quad->u1) - 1);
                            quad->u3 = (u8) ((quad->u3) - 1);
                        }
                        if (quad->y0 > quad->y3) {
                            quad->v2 = (u8) ((quad->v2) - 1);
                            quad->v3 = (u8) ((quad->v3) - 1);
                        }

                        *(s32 *)&quad->r0 = render_params->color.word;
                        quad->code = 0x2CU;
                        if ((dungeon_floor_flags & FLOOR_TRAPS_VISIBLE) && (((DebugEntry *)floor_objects)[entry_index].b3 & 0x80)) {
                            quad->code = 0x2EU;
                        }
                        AddPrim(scr->ordering_table + scr->sort_depth, quad);
                        if (!((quad->code) & 2)) {
                            SetTransMatrix(&saved_matrix);
                            SetRotMatrix(&saved_matrix);
                            world_pos_x = scr->position.vx;
                            world_pos_y = (u16)scr->position.vy;
                            scr->position.vz = sample_terrain_surface_height(world_pos_x, world_pos_y,
                                (s16)(shadow_scale[2] = (s16)scr->position.vz - 4));
                            depth_or_height = RotTransPers(&scr->position, (s32 *)&scr->screen_origin, depth_cue, transform_flags);
                            scr->sort_depth = depth_or_height;
                            depth_or_height = (u32)depth_or_height * 4;
                            matrix_base->t[2] = depth_or_height;
                            scr->sort_depth -= 3;
                            projected_y = scr->screen_origin.y;
                            scr->screen_origin.x = (u16) ((scr->screen_origin.x) - 0xA0);
                            ground_height = (u16)scr->position.vz;
                            ground_height_shifted = ((s32) ground_height) << 0x10;
                            scr->screen_origin.y = (u16) (projected_y - 0x78);
                            height_scale = ((shadow_scale[2] - (ground_height_shifted >> 0x10)) << 5) + 0x1000;
                            shadow_scale[2] = height_scale;
                            if (height_scale < 0) {
                                shadow_scale[2] = 0;
                            }
                            scale_component = shadow_scale[2];
                            scr->angles.vy = 0U;
                            shadow_scale[0] = scale_component;
                            scale_component += (s32) (((u32) scale_component) >> 0x1F);
                            scale_component >>= 1;
                            shadow_scale[1] = scale_component;
                            {
                                u16 shadow_pitch = (u16) (0 - camera.pitch);
                                u16 shadow_roll = (u16) ((((u16)(game_base->view.view_rotation_offset.parts.view_rotation_offset_z))) - camera.yaw);
                                scr->angles.vx = (s16) shadow_pitch;
                                scr->angles.vz = (s16) shadow_roll;
                            }
                            RotMatrix(&scr->angles, rotation_matrix);
                            CompMatrix(&sprite_projection_matrix, rotation_matrix, view_matrix);
                            ScaleMatrix(view_matrix, shadow_scale);
                            SetTransMatrix(view_matrix);
                            SetRotMatrix(view_matrix);
                            {
                                u16 right_x;
                                u16 left_x;
                                quad = scr->packet_cursor;
                                RotTransPers4(&scr->vertices[0], &scr->vertices[1], &scr->vertices[2],
                                    &scr->vertices[3], (s32 *)&scr->projected_vertices[0], (s32 *)&scr->projected_vertices[1], (s32 *)&scr->projected_vertices[2], (s32 *)&scr->projected_vertices[3],
                                    depth_cue, transform_flags,
                                    (left_x = scr->vertices[0].vx,
                                     scr->packet_cursor = quad + 1, right_x =
                                     scr->vertices[1].vx, left_x += 6, scr->vertices[0].vx = left_x,
                                     right_x += 6, scr->vertices[1].vx = right_x, *((GeomSideEffects *) 0)));
                            }
                            quad->x0 =
                                (u16) (((s32) (scr->projected_vertices[0].x)) + ((s32) (scr->screen_origin.x)));
                            quad->y0 =
                                (u16) (((s32) (scr->projected_vertices[0].y)) + ((s32) (scr->screen_origin.y)));
                            quad->x1 =
                                (u16) (((s32) (scr->projected_vertices[1].x)) + ((s32) (scr->screen_origin.x)));
                            quad->y1 =
                                (u16) (((s32) (scr->projected_vertices[1].y)) + ((s32) (scr->screen_origin.y)));
                            quad->x2 =
                                (u16) (((s32) (scr->projected_vertices[2].x)) + ((s32) (scr->screen_origin.x)));
                            quad->y2 =
                                (u16) (((s32) (scr->projected_vertices[2].y)) + ((s32) (scr->screen_origin.y)));
                            quad->x3 =
                                (u16) (((s32) (scr->projected_vertices[3].x)) + ((s32) (scr->screen_origin.x)));
                            quad->y3 =
                                (u16) (((s32) (scr->projected_vertices[3].y)) + ((s32) (scr->screen_origin.y)));
                            ((GpuLinkTag *)&quad->tag)->len = 9;
                            *(s32 *)&quad->u0 =
                                (((s32) (scr->uv_v_start)) + ((s32) (scr->uv_u_start)))
                            + 0x7FC00000;
                            shadow_yaw = (s32) (scr->uv_v_start);
                            shadow_yaw += ((s32) (scr->uv_u_extent));
                            *(s32 *)&quad->u1 =
                                shadow_yaw + ((((s16)(part_header->tpage))) << 0x10);
                            *(s16 *)&quad->u2 =
                                (s16) ((scr->uv_v_extent) + (scr->uv_u_start));
                            *(s16 *)&quad->u3 =
                                (s16) ((scr->uv_v_extent) + (scr->uv_u_extent));
                            if (quad->x0
                                > quad->x3) {
                                quad->u1 =
                                    (u8) ((quad->u1) - 1);
                                quad->u3 =
                                    (u8) ((quad->u3) - 1);
                            }
                            if (quad->y0
                                > quad->y3) {
                                quad->v2 =
                                    (u8) ((quad->v2) - 1);
                                quad->v3 =
                                    (u8) ((quad->v3) - 1);
                            }

                            *(s32 *)&quad->r0 =
                                render_params->color.word;
                            quad->code = 0x2CU;
                            AddPrim(scr->ordering_table + scr->sort_depth, quad);
                        }
                    }
                }

                if ((s8) part_header->flags < 0) {
                    break;
                }
                part_header = part_header + 1;
                }
            }
            }
            SetTransMatrix(&saved_matrix);
            SetRotMatrix(&saved_matrix);
        }
    }
    } while (++entry_index < 0x20);
    game_base->draw_buffer->packetCursor =
         (scr->packet_cursor);
    return 0;
}
