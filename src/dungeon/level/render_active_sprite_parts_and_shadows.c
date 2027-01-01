#include "shared/gpu_packets.h"
#include "engine/graphics/sprite_scratch.h"
#include "dungeon/level/floor_flags.h"
#include "dungeon/level/floor_object_positions.h"
#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/item_ids.h"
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
s32 draw_active_sprite_parts_and_shadows(ActorRecord *unused_body, ObjectPosition *unused_position,
                                         SpriteFrameState *sprite) {
    MATRIX saved_matrix;
    s32 entry_index;
    MATRIX *rotation_matrix;
    MATRIX *view_matrix;

    GameWork *game_base = &g_game_work;
    MATRIX *projection_matrix;

    SpriteQuadScratch *scr;
    SVECTOR camera;

    VECTOR shadow_scale;
    s16 corner_x;
    s16 corner_y;
    s16 sprite_corner_x;
    s16 sprite_corner_y;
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
    camera.vx = game_base->view.camera_rotation.parts.camera_rotation_x;
    camera.vy = game_base->view.camera_rotation.parts.camera_rotation_y;
    camera.vz = game_base->view.camera_rotation.parts.viewAngle;
    scr->packet_cursor = primitive_buffer;
    ReadRotMatrix(&saved_matrix);
    entry_index = 0;
    rotation_matrix = &scr->matrix_D0;
    view_matrix = &scr->matrix_50;
    projection_matrix = &sprite_projection_matrix;
    do {
        if ((!(floor_objects[entry_index].flags & TRAP_HIDDEN) || (dungeon_floor_flags & FLOOR_TRAPS_VISIBLE)) &&
            floor_objects[entry_index].kind != ITEM_KIND_NONE && floor_objects[entry_index].subtype != 0) {
            DungeonFloorObjectPosition *positions;
            positions = dungeon_floor_object_positions;
            sprite_entry = &positions[entry_index];
            if (sprite_entry->flags & FLOOR_OBJECT_ANIMATED) {
                /* A floor object is no sprite state: frame_entry, frame_index, frame_ticks, sprite_source and flags
                 * stand where a sprite state has them, and the frame step uses only these. The texture upload also
                 * reads animation_resource at +0x28, which lies in the next object. */
                advance_sprite_animation_and_textures((SpriteFrameState *)sprite_entry);
            }
            scr->position.vx = tile_center(sprite_entry->x);
            scr->position.vy = tile_center(sprite_entry->y);
            entry_height = sprite_entry->ground_height;
            scr->position.vz = entry_height;
            /* Attachment commands are skipped, and every entry has the same texture stride. */
            part_header = sprite_entry->sprite_source;
            sprite_entry->height = entry_height;
            if (part_header != NULL) {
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
                            scr->uv_u_start = part_header->rect.u0;
                            scr->uv_u_extent = part_header->rect.width;
                            if (scr->uv_u_start + scr->uv_u_extent >= SPRITE_UV_OVERFLOW_BIT) {
                                scr->uv_u_extent--;
                            }
                            scr->uv_v_start = part_header->rect.v0;
                            scr->uv_v_extent = part_header->rect.height;
                            if (scr->uv_v_start + scr->uv_v_extent >= SPRITE_UV_OVERFLOW_BIT) {
                                scr->uv_v_extent--;
                            }
                            corner_x = part_header->offset_x;
                            quad = scr->packet_cursor;
                            scr->vertices[0].vx = scr->vertices[2].vx = corner_x;
                            corner_x += scr->uv_u_extent;
                            scr->vertices[1].vx = scr->vertices[3].vx = corner_x;
                            corner_y = part_header->offset_y;
                            scr->vertices[0].vy = scr->vertices[1].vy = corner_y;
                            corner_y += scr->uv_v_extent;
                            scr->vertices[2].vy = scr->vertices[3].vy = corner_y;
                            scr->packet_cursor = quad + 1;
                            scr->sort_depth =
                                RotAverage4(&scr->vertices[0], &scr->vertices[1], &scr->vertices[2], &scr->vertices[3],
                                            (s32 *)&quad->x0, (s32 *)&quad->x1, (s32 *)&quad->x2, (s32 *)&quad->x3,
                                            &scr->depth_cue, &scr->gte_flag);
                            if (scr->sort_depth < GPU_ORDER_DEPTH_LIMIT) {
                                if (SPRITE_ON_SCREEN(quad->x0, quad->y0) |
                                    SPRITE_ON_SCREEN(quad->x1, quad->y1) |
                                    SPRITE_ON_SCREEN(quad->x2, quad->y2) |
                                    SPRITE_ON_SCREEN(quad->x3, quad->y3)) {
                                    scr->uv_u_extent += scr->uv_u_start;
                                    scr->uv_v_extent += scr->uv_v_start;
                                    scr->uv_v_start <<= SPRITE_UV_COMPONENT_BITS;
                                    scr->uv_v_extent <<= SPRITE_UV_COMPONENT_BITS;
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

                                    quad->color.word = sprite->color.word;
                                    SetPolyFT4(quad);
                                    quad->color.c.cd |= GPU_CODE_SEMI_TRANS;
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
                    scr->sort_depth =
                        RotTransPers(&scr->position, &scr->screen_origin.word, &scr->depth_cue, &scr->gte_flag);
                    projection_matrix->t[2] = scr->sort_depth * SPRITE_Z_PER_OTZ;
                    scr->sort_depth -= 4;
                    if (scr->sort_depth >= GPU_ORDER_DEPTH_LIMIT) {
                        continue;
                    }
                    scr->screen_origin.point.x -= SPRITE_GEOM_OFFSET_X;
                    scr->screen_origin.point.y -= SPRITE_GEOM_OFFSET_Y;

                    scr->angles.vx = sprite->angle_x + (camera.vx >> 1);
                    scr->angles.vz = game_base->view.view_rotation_offset.vz + (sprite->angle_z - camera.vy);

                    scr->angles.vy = sprite->angle_y;
                    RotMatrix(&scr->angles, rotation_matrix);
                    CompMatrix(&sprite_projection_matrix, rotation_matrix, view_matrix);
                    SetTransMatrix(view_matrix);
                    SetRotMatrix(view_matrix);
                    for (;;) {
                        if (!(part_header->flags & SPRITE_PART_CALLBACK)) {
                            scr->uv_u_start = part_header->rect.u0;
                            scr->uv_v_start = part_header->rect.v0;
                            scr->uv_u_extent = part_header->rect.width;
                            scr->uv_v_extent = part_header->rect.height;
                            sprite_corner_x = part_header->offset_x;
                            scr->vertices[0].vx = scr->vertices[2].vx = sprite_corner_x;
                            sprite_corner_x += scr->uv_u_extent;
                            scr->vertices[1].vx = scr->vertices[3].vx = sprite_corner_x;
                            sprite_corner_y = part_header->offset_y;
                            scr->vertices[0].vy = scr->vertices[1].vy = sprite_corner_y;
                            sprite_corner_y += scr->uv_v_extent;
                            scr->vertices[2].vy = scr->vertices[3].vy = sprite_corner_y;
                            RotTransPers4(&scr->vertices[0], &scr->vertices[1], &scr->vertices[2], &scr->vertices[3],
                                          &scr->projected_vertices[0].word, &scr->projected_vertices[1].word,
                                          &scr->projected_vertices[2].word, &scr->projected_vertices[3].word,
                                          &scr->depth_cue, &scr->gte_flag);
                            quad = scr->packet_cursor;
                            scr->packet_cursor = quad + 1;
                            quad->x0 = scr->projected_vertices[0].point.x + scr->screen_origin.point.x;
                            quad->y0 = scr->projected_vertices[0].point.y + scr->screen_origin.point.y;
                            quad->x1 = scr->projected_vertices[1].point.x + scr->screen_origin.point.x;
                            quad->y1 = scr->projected_vertices[1].point.y + scr->screen_origin.point.y;
                            quad->x2 = scr->projected_vertices[2].point.x + scr->screen_origin.point.x;
                            quad->y2 = scr->projected_vertices[2].point.y + scr->screen_origin.point.y;
                            quad->x3 = scr->projected_vertices[3].point.x + scr->screen_origin.point.x;
                            quad->y3 = scr->projected_vertices[3].point.y + scr->screen_origin.point.y;
                            if (SPRITE_ON_SCREEN(quad->x0, quad->y0) |
                                SPRITE_ON_SCREEN(quad->x1, quad->y1) |
                                SPRITE_ON_SCREEN(quad->x2, quad->y2) |
                                SPRITE_ON_SCREEN(quad->x3, quad->y3)) {
                                setlen(quad, GPU_POLY_FT4_LENGTH);
                                scr->uv_u_extent += scr->uv_u_start - 1;
                                if (scr->uv_u_extent & SPRITE_UV_OVERFLOW_BIT) {
                                    scr->uv_u_extent--;
                                }
                                scr->uv_v_extent += scr->uv_v_start - 1;
                                if (scr->uv_v_extent & SPRITE_UV_OVERFLOW_BIT) {
                                    scr->uv_v_extent--;
                                }
                                scr->uv_v_start <<= SPRITE_UV_COMPONENT_BITS;
                                scr->uv_v_extent <<= SPRITE_UV_COMPONENT_BITS;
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

                                quad->color.word = sprite->color.word;
                                quad->color.c.cd = GPU_POLY_FT4;
                                if ((dungeon_floor_flags & FLOOR_TRAPS_VISIBLE) &&
                                    (floor_objects[entry_index].flags & TRAP_HIDDEN)) {
                                    quad->color.c.cd = GPU_POLY_FT4 | GPU_CODE_SEMI_TRANS;
                                }
                                AddPrim(scr->ordering_table + scr->sort_depth, quad);
                                if (!(quad->color.c.cd & GPU_CODE_SEMI_TRANS)) {
                                    SetTransMatrix(&saved_matrix);
                                    SetRotMatrix(&saved_matrix);
                                    scr->position.vz = sample_terrain_surface_height(
                                        scr->position.vx, scr->position.vy, shadow_scale.vz = scr->position.vz - 4);
                                    scr->sort_depth = RotTransPers(&scr->position, &scr->screen_origin.word,
                                                                   &scr->depth_cue, &scr->gte_flag);
                                    projection_matrix->t[2] = scr->sort_depth * SPRITE_Z_PER_OTZ;
                                    scr->sort_depth -= 3;
                                    scr->screen_origin.point.x -= SPRITE_GEOM_OFFSET_X;
                                    scr->screen_origin.point.y -= SPRITE_GEOM_OFFSET_Y;
                                    shadow_scale.vz = ((shadow_scale.vz - scr->position.vz) << 5) + ONE;
                                    if (shadow_scale.vz < 0) {
                                        shadow_scale.vz = 0;
                                    }
                                    shadow_scale.vx = shadow_scale.vz;
                                    shadow_scale.vy = shadow_scale.vz / 2;
                                    scr->angles.vy = 0;
                                    scr->angles.vx = -camera.vx;
                                    scr->angles.vz = game_base->view.view_rotation_offset.vz - camera.vy;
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
                                                  &scr->vertices[3], &scr->projected_vertices[0].word,
                                                  &scr->projected_vertices[1].word, &scr->projected_vertices[2].word,
                                                  &scr->projected_vertices[3].word, &scr->depth_cue, &scr->gte_flag);
                                    quad->x0 = scr->projected_vertices[0].point.x + scr->screen_origin.point.x;
                                    quad->y0 = scr->projected_vertices[0].point.y + scr->screen_origin.point.y;
                                    quad->x1 = scr->projected_vertices[1].point.x + scr->screen_origin.point.x;
                                    quad->y1 = scr->projected_vertices[1].point.y + scr->screen_origin.point.y;
                                    quad->x2 = scr->projected_vertices[2].point.x + scr->screen_origin.point.x;
                                    quad->y2 = scr->projected_vertices[2].point.y + scr->screen_origin.point.y;
                                    quad->x3 = scr->projected_vertices[3].point.x + scr->screen_origin.point.x;
                                    quad->y3 = scr->projected_vertices[3].point.y + scr->screen_origin.point.y;
                                    setlen(quad, GPU_POLY_FT4_LENGTH);
                                    /* BYTES: Writing the palette separately changes the UV transfer. */
                                    *(s32 *)&quad->u0 = scr->uv_v_start + scr->uv_u_start + SHADOW_CLUT_PACKED;
                                    /* BYTES: Writing the texture page separately changes the UV transfer. */
                                    *(s32 *)&quad->u1 =
                                        scr->uv_v_start + scr->uv_u_extent + ((s16)part_header->tpage << 16);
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

                                    quad->color.word = sprite->color.word;
                                    quad->color.c.cd = GPU_POLY_FT4;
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
    } while (++entry_index < FLOOR_OBJECT_COUNT);
    game_base->draw_buffer->packetCursor = scr->packet_cursor;
    return 0;
}
