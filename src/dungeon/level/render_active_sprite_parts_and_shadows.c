#include "shared/gpu_packets.h"
#include "engine/graphics/sprite_scratch.h"
#include "dungeon/level/floor_flags.h"
#include "dungeon/level/floor_object_positions.h"
#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "slus/data.h"
#include "shared/game_work.h"
#include "shared/dungeon_floor.h"

#include "slus.h"
#include "dungeon/level.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "shared/sprite_part_command.h"

#include "sdk/libgte.h"

/* Render active dungeon sprite parts and their ground shadows into the ordering table. */
s32 render_active_sprite_parts_and_shadows(ActorRecord *unused_body, ObjectPosition *unused_position, SpriteFrameState *sprite)
{
    MATRIX saved_matrix;
    s32 entry_index;
    MATRIX *rotation_matrix;
    MATRIX *view_matrix;

    GameWork *game_base = &g_game_work;
    MATRIX *matrix_base;

    SpriteQuadScratch *scr;
    struct { u16 pitch; u16 yaw; u16 roll; } camera;

    VECTOR shadow_scale;
    s16 world_corner_x;
    s16 world_corner_y;
    s16 sprite_corner_x;
    s16 sprite_corner_y;
    s32 height_scale;
    s32 texture_right;
    s32 texture_bottom;
    s32 texture_extent;
    s32 sprite_third_visible;
    s32 sprite_pair_visible;
    s32 sprite_triple_visible;
    s32 sprite_second_visible;
    s32 sprite_fourth_visible;
    u16 entry_height;
    void *primitive_buffer;
    DungeonFloorObjectPosition *sprite_entry;
    POLY_FT4 *quad;
    SpritePartTexture *part_header;
    GpuContext *render_state;
    /* BYTES: Projection, UV and color transfers use packed packet words or pairs. */
    scr = SPRITE_SCRATCH;
    render_state = g_game_work.draw_buffer;
    primitive_buffer = render_state->packetCursor;
    scr->ordering_table = &render_state->orderTag[GPU_ORDER_DEPTH_BASE];
    scr->vertices[0].vz = scr->vertices[1].vz = scr->vertices[2].vz = scr->vertices[3].vz = 0;
    camera.pitch = game_base->view.camera_rotation.parts.camera_rotation_x;
    camera.yaw = game_base->view.camera_rotation.parts.camera_rotation_y;
    camera.roll = game_base->view.camera_rotation.parts.viewAngle;
    scr->packet_cursor = primitive_buffer;
    ReadRotMatrix(&saved_matrix);
    entry_index = 0;
    rotation_matrix = &scr->matrix_D0;
    view_matrix = &scr->matrix_50;
    matrix_base = &sprite_projection_matrix;
    do {
        if ((!(floor_objects[entry_index].flags & TRAP_HIDDEN) || (dungeon_floor_flags & FLOOR_TRAPS_VISIBLE)) &&
            floor_objects[entry_index].kind != 0 && floor_objects[entry_index].subtype != 0) {
            DungeonFloorObjectPosition *positions;
            positions = dungeon_floor_object_positions;
            sprite_entry = &positions[entry_index];
            if (sprite_entry->flags & FLOOR_OBJECT_ANIMATED) {
                /* A floor object has the first 0x18 bytes of a sprite state. The frame step uses nothing behind them;
                 * the texture upload also reads animation_resource at +0x28, which lies in the next object. */
                advance_sprite_animation_and_textures((SpriteFrameState *)sprite_entry);
            }
            scr->position.vx = (sprite_entry->x << 6) + 0x20;
            scr->position.vy = (sprite_entry->y << 6) + 0x20;
            entry_height = sprite_entry->ground_height;
            scr->position.vz = entry_height;
            /* Attachment commands are skipped, and every entry has the same texture stride. */
            part_header = sprite_entry->sprite_source;
            sprite_entry->height = entry_height;
            if (part_header != 0) {
                if (sprite_entry->flags & FLOOR_OBJECT_LIES_FLAT) {
                    scr->input.vx = 0x2000;
                    scr->input.vy = 0x2000;
                    scr->input.vz = 0x2000;
                    scr->angles.vx = 0;
                    scr->angles.vy = 0;
                    scr->angles.vz = 0;
                    scr->matrix_D0.t[0] = scr->position.vx;
                    scr->matrix_D0.t[1] = scr->position.vy;
                    scr->matrix_D0.t[2] = scr->position.vz;
                    RotMatrix(&scr->angles, rotation_matrix);
                    CompMatrix(&saved_matrix, rotation_matrix, view_matrix);
                    ScaleMatrix(view_matrix, &scr->input);
                    SetTransMatrix(view_matrix);
                    SetRotMatrix(view_matrix);
                    for (;;) {
                        if (!(part_header->flags & SPRITE_PART_CALLBACK)) {
                            scr->uv_u_start = part_header->u0;
                            scr->uv_u_extent = part_header->width;
                            if ((s32)(scr->uv_u_start + scr->uv_u_extent) >= 0x100) {
                                scr->uv_u_extent--;
                            }
                            scr->uv_v_start = part_header->v0;
                            scr->uv_v_extent = part_header->height;
                            if ((s32)(scr->uv_v_start + scr->uv_v_extent) >= 0x100) {
                                scr->uv_v_extent--;
                            }
                            world_corner_x = part_header->offset_x;
                            quad = scr->packet_cursor;
                            scr->vertices[0].vx = scr->vertices[2].vx = world_corner_x;
                            world_corner_x += scr->uv_u_extent;
                            scr->vertices[1].vx = scr->vertices[3].vx = world_corner_x;
                            world_corner_y = part_header->offset_y;
                            scr->vertices[0].vy = scr->vertices[1].vy = world_corner_y;
                            world_corner_y += scr->uv_v_extent;
                            scr->vertices[2].vy = scr->vertices[3].vy = world_corner_y;
                            scr->packet_cursor = quad + 1;
                            scr->sort_depth = RotAverage4(&scr->vertices[0], &scr->vertices[1], &scr->vertices[2],
                                &scr->vertices[3], (s32 *)&quad->x0, (s32 *)&quad->x1, (s32 *)&quad->x2, (s32 *)&quad->x3,
                                &scr->depth_cue, &scr->gte_flag);
                            if (scr->sort_depth < GPU_ORDER_DEPTH_LIMIT) {
                                if (SPRITE_ON_SCREEN(quad->x0, quad->y0) |
                                    SPRITE_ON_SCREEN(quad->x1, quad->y1) |
                                    SPRITE_ON_SCREEN(quad->x2, quad->y2) |
                                    SPRITE_ON_SCREEN(quad->x3, quad->y3)) {
                                    scr->uv_u_extent += scr->uv_u_start;
                                    scr->uv_v_extent += scr->uv_v_start;
                                    scr->uv_v_start <<= 8;
                                    scr->uv_v_extent <<= 8;
                                    quad->clut = part_header->clut;
                                    /* BYTES: Separate U and V stores change the texture setup. */
                                    *(s16 *)&quad->u0 = scr->uv_v_start + scr->uv_u_start;
                                    /* BYTES: Separate U and V stores change the texture setup. */
                                    *(s16 *)&quad->u1 = scr->uv_v_start + scr->uv_u_extent;
                                    quad->tpage = part_header->tpage;
                                    /* BYTES: Separate U and V stores change the texture setup. */
                                    *(s16 *)&quad->u2 = scr->uv_v_extent + scr->uv_u_start;
                                    /* BYTES: Separate U and V stores change the texture setup. */
                                    *(s16 *)&quad->u3 = scr->uv_v_extent + scr->uv_u_extent;

                                    /* BYTES: Storing the color by member changes the compiled unit. */
                                    *(s32 *)&quad->r0 = sprite->color.word;
                                    SetPolyFT4(quad);
                                    quad->code |= GPU_CODE_SEMI_TRANS;
                                    AddPrim(scr->ordering_table + scr->sort_depth, quad);
                                }
                            }
                        }

                        if (part_header->flags < 0) {
                            break;
                        }
                        part_header++;
                    }
                } else {
                    scr->matrix_D0.t[0] = 0;
                    scr->matrix_D0.t[1] = 0;
                    scr->matrix_D0.t[2] = 0;
                    scr->sort_depth = RotTransPers(&scr->position, (s32 *)&scr->screen_origin, &scr->depth_cue, &scr->gte_flag);
                    matrix_base->t[2] = scr->sort_depth * 4;
                    scr->sort_depth -= 4;
                    if (scr->sort_depth >= GPU_ORDER_DEPTH_LIMIT) {
                        continue;
                    }
                    scr->screen_origin.x -= 0xA0;
                    scr->screen_origin.y -= 0x78;

                    scr->angles.vx = sprite->angle_x + ((s16)camera.pitch >> 1);
                    scr->angles.vz = game_base->view.view_rotation_offset.vz + (sprite->angle_z - camera.yaw);

                    scr->angles.vy = sprite->angle_y;
                    RotMatrix(&scr->angles, rotation_matrix);
                    CompMatrix(&sprite_projection_matrix, rotation_matrix, view_matrix);
                    SetTransMatrix(view_matrix);
                    SetRotMatrix(view_matrix);
                    for (;;) {
                        if (!(part_header->flags & SPRITE_PART_CALLBACK)) {
                            scr->uv_u_start = part_header->u0;
                            scr->uv_v_start = part_header->v0;
                            scr->uv_u_extent = part_header->width;
                            scr->uv_v_extent = part_header->height;
                            sprite_corner_x = part_header->offset_x;
                            scr->vertices[0].vx = scr->vertices[2].vx = sprite_corner_x;
                            sprite_corner_x += scr->uv_u_extent;
                            scr->vertices[1].vx = scr->vertices[3].vx = sprite_corner_x;
                            sprite_corner_y = part_header->offset_y;
                            scr->vertices[0].vy = scr->vertices[1].vy = sprite_corner_y;
                            sprite_corner_y += scr->uv_v_extent;
                            scr->vertices[2].vy = scr->vertices[3].vy = sprite_corner_y;
                            RotTransPers4(&scr->vertices[0], &scr->vertices[1], &scr->vertices[2], &scr->vertices[3], (s32 *)&scr->projected_vertices[0],
                                (s32 *)&scr->projected_vertices[1], (s32 *)&scr->projected_vertices[2], (s32 *)&scr->projected_vertices[3], &scr->depth_cue, &scr->gte_flag);
                            quad = scr->packet_cursor;
                            scr->packet_cursor = quad + 1;
                            quad->x0 = scr->projected_vertices[0].x + scr->screen_origin.x;
                            quad->y0 = scr->projected_vertices[0].y + scr->screen_origin.y;
                            quad->x1 = scr->projected_vertices[1].x + scr->screen_origin.x;
                            quad->y1 = scr->projected_vertices[1].y + scr->screen_origin.y;
                            quad->x2 = scr->projected_vertices[2].x + scr->screen_origin.x;
                            quad->y2 = scr->projected_vertices[2].y + scr->screen_origin.y;
                            sprite_pair_visible = 0;
                            quad->x3 = scr->projected_vertices[3].x + scr->screen_origin.x;
                            quad->y3 = scr->projected_vertices[3].y + scr->screen_origin.y;
                            if (quad->x0 >= -0x20 && quad->x0 <= 0x160) {
                                sprite_pair_visible = quad->y0 >= -0x20 && quad->y0 <= 0x100;
                            }
                            sprite_second_visible = 0;
                            if (quad->x1 >= -0x20 && quad->x1 <= 0x160) {
                                sprite_second_visible = quad->y1 >= -0x20 && quad->y1 <= 0x100;
                            }
                            sprite_third_visible = 0;
                            sprite_pair_visible |= sprite_second_visible;
                            if (quad->x2 >= -0x20 && quad->x2 <= 0x160) {
                                sprite_third_visible = quad->y2 >= -0x20 && quad->y2 <= 0x100;
                            }
                            sprite_fourth_visible = 0;
                            sprite_triple_visible = sprite_pair_visible | sprite_third_visible;
                            if (quad->x3 >= -0x20 && quad->x3 <= 0x160) {
                                sprite_fourth_visible = quad->y3 >= -0x20 && quad->y3 <= 0x100;
                            }
                            if ((sprite_triple_visible | sprite_fourth_visible) != 0) {
                                setlen(quad, GPU_POLY_FT4_LENGTH);
                                texture_extent = (scr->uv_u_extent) - 1;
                                texture_right = texture_extent + (scr->uv_u_start);
                                scr->uv_u_extent = texture_right;
                                if (texture_right & 0x100) {
                                    scr->uv_u_extent = texture_right - 1;
                                }
                                texture_extent = (scr->uv_v_extent) - 1;
                                texture_bottom = texture_extent + (scr->uv_v_start);
                                scr->uv_v_extent = texture_bottom;
                                if (texture_bottom & 0x100) {
                                    scr->uv_v_extent = texture_bottom - 1;
                                }
                                scr->uv_v_start <<= 8;
                                scr->uv_v_extent <<= 8;
                                /* BYTES: Separate U and V stores change the texture setup. */
                                *(s16 *)&quad->u0 = scr->uv_v_start + scr->uv_u_start;
                                quad->clut = part_header->clut;
                                /* BYTES: Separate U and V stores change the texture setup. */
                                *(s16 *)&quad->u1 = scr->uv_v_start + scr->uv_u_extent;
                                quad->tpage = part_header->tpage;
                                /* BYTES: Separate U and V stores change the texture setup. */
                                *(s16 *)&quad->u2 = scr->uv_v_extent + scr->uv_u_start;
                                /* BYTES: Separate U and V stores change the texture setup. */
                                *(s16 *)&quad->u3 = scr->uv_v_extent + scr->uv_u_extent;
                                if (quad->x0 > quad->x3) {
                                    quad->u1--;
                                    quad->u3--;
                                }
                                if (quad->y0 > quad->y3) {
                                    quad->v2--;
                                    quad->v3--;
                                }

                                /* BYTES: Storing the color by member changes the compiled unit. */
                                *(s32 *)&quad->r0 = sprite->color.word;
                                quad->code = GPU_POLY_FT4;
                                if ((dungeon_floor_flags & FLOOR_TRAPS_VISIBLE) && (floor_objects[entry_index].flags & TRAP_HIDDEN)) {
                                    quad->code = GPU_POLY_FT4 | GPU_CODE_SEMI_TRANS;
                                }
                                AddPrim(scr->ordering_table + scr->sort_depth, quad);
                                if (!(quad->code & GPU_CODE_SEMI_TRANS)) {
                                    SetTransMatrix(&saved_matrix);
                                    SetRotMatrix(&saved_matrix);
                                    scr->position.vz = sample_terrain_surface_height(scr->position.vx, scr->position.vy, shadow_scale.vz = scr->position.vz - 4);
                                    scr->sort_depth = RotTransPers(&scr->position, (s32 *)&scr->screen_origin, &scr->depth_cue, &scr->gte_flag);
                                    matrix_base->t[2] = scr->sort_depth * 4;
                                    scr->sort_depth -= 3;
                                    scr->screen_origin.x -= 0xA0;
                                    scr->screen_origin.y -= 0x78;
                                    height_scale = ((shadow_scale.vz - scr->position.vz) << 5) + 0x1000;
                                    shadow_scale.vz = height_scale;
                                    if (height_scale < 0) {
                                        shadow_scale.vz = 0;
                                    }
                                    shadow_scale.vx = shadow_scale.vz;
                                    shadow_scale.vy = shadow_scale.vz / 2;
                                    scr->angles.vy = 0;
                                    scr->angles.vx = 0 - camera.pitch;
                                    scr->angles.vz = game_base->view.view_rotation_offset.vz - camera.yaw;
                                    RotMatrix(&scr->angles, rotation_matrix);
                                    CompMatrix(&sprite_projection_matrix, rotation_matrix, view_matrix);
                                    ScaleMatrix(view_matrix, &shadow_scale);
                                    SetTransMatrix(view_matrix);
                                    SetRotMatrix(view_matrix);
                                    quad = scr->packet_cursor;
                                    scr->packet_cursor = quad + 1;
                                    scr->vertices[0].vx += 6;
                                    scr->vertices[1].vx += 6;
                                    RotTransPers4(&scr->vertices[0], &scr->vertices[1], &scr->vertices[2],
                                        &scr->vertices[3], (s32 *)&scr->projected_vertices[0], (s32 *)&scr->projected_vertices[1], (s32 *)&scr->projected_vertices[2], (s32 *)&scr->projected_vertices[3],
                                        &scr->depth_cue, &scr->gte_flag);
                                    quad->x0 = scr->projected_vertices[0].x + scr->screen_origin.x;
                                    quad->y0 = scr->projected_vertices[0].y + scr->screen_origin.y;
                                    quad->x1 = scr->projected_vertices[1].x + scr->screen_origin.x;
                                    quad->y1 = scr->projected_vertices[1].y + scr->screen_origin.y;
                                    quad->x2 = scr->projected_vertices[2].x + scr->screen_origin.x;
                                    quad->y2 = scr->projected_vertices[2].y + scr->screen_origin.y;
                                    quad->x3 = scr->projected_vertices[3].x + scr->screen_origin.x;
                                    quad->y3 = scr->projected_vertices[3].y + scr->screen_origin.y;
                                    setlen(quad, GPU_POLY_FT4_LENGTH);
                                    /* BYTES: Writing the palette separately changes the UV transfer. */
                                    *(s32 *)&quad->u0 = scr->uv_v_start + scr->uv_u_start + 0x7FC00000;
                                    /* BYTES: Writing the texture page separately changes the UV transfer. */
                                    *(s32 *)&quad->u1 = scr->uv_v_start + scr->uv_u_extent + ((s16)part_header->tpage << 0x10);
                                    /* BYTES: Separate U and V stores change the texture setup. */
                                    *(s16 *)&quad->u2 = scr->uv_v_extent + scr->uv_u_start;
                                    /* BYTES: Separate U and V stores change the texture setup. */
                                    *(s16 *)&quad->u3 = scr->uv_v_extent + scr->uv_u_extent;
                                    if (quad->x0 > quad->x3) {
                                        quad->u1--;
                                        quad->u3--;
                                    }
                                    if (quad->y0 > quad->y3) {
                                        quad->v2--;
                                        quad->v3--;
                                    }

                                    /* BYTES: Storing the color by member changes the compiled unit. */
                                    *(s32 *)&quad->r0 = sprite->color.word;
                                    quad->code = GPU_POLY_FT4;
                                    AddPrim(scr->ordering_table + scr->sort_depth, quad);
                                }
                            }
                        }

                        if (part_header->flags < 0) {
                            break;
                        }
                        part_header++;
                    }
                }
                SetTransMatrix(&saved_matrix);
                SetRotMatrix(&saved_matrix);
            }
        }
    } while (++entry_index < 0x20);
    game_base->draw_buffer->packetCursor = scr->packet_cursor;
    return 0;
}
