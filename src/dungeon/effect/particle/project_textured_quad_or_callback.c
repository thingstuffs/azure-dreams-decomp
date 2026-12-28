#include "common.h"
#include "dungeon/monster/direction_offset.h"
#include "engine/graphics/sprite_packet.h"
#include "shared/dungeon_effect_views.h"
#include "shared/dungeon_floor.h"
#include "shared/entity.h"
#include "shared/gpu_packets.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "sdk/libc.h"
#include "shared/audio_commands.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "sdk/libgpu.h"
#include "dungeon/actor/status.h"
/* Effect quad projection, child particle updates, and a moving status-effect sequence. */

struct ObjectPosition;
#include "dungeon/effect/particle/project_textured_quad_or_callback.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "engine/graphics.h"
#include "sdk/libgte.h"
#include "dungeon/item/message.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/effect/particle.h"
#include "dungeon/system.h"
#include "shared/object_node_flags.h"
#include "shared/object_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/data.h"
#include "modules/dungeon_native_abi.h"
#include "dungeon/effect/screen.h"
#include "shared/game_work.h"
#include "sdk/libgte_matrix.h"
#include "sdk/libgpu_packets.h"
#include "dungeon/effect/shaded_quad_scratch.h"
#include "sdk/libgpu_types.h"
#include "engine/graphics/sprite_scratch.h"
#include "shared/dungeon_moving_views.h"
#include "shared/entity_height_offsets.h"
#include "shared/slus_callbacks.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
void (*const dungeon_1894800_entry)(TargetParticleStatusSpellBody *, ObjectPosition *, SpriteFrameState *) = update_dewall_spell;



/* Applies a directional effect and reports the result for flagged entities. */
void apply_water_protect_status(ActorRecord *entity, s32 direction, ActorRecord *caster)
{
    void *message_start;
    void *message_end;

    if (try_reflect_spell_with_mirror(entity, ACTOR_ELEMENT_WATER, caster) == 0) {
        /*
         * BUG: set_or_clear_actor_status_slot returns a slot index (0..3), or -1 on
         * failure. Testing it as nonzero misreports slot 0 as failure and -1 as success.
         * Slot-0 success instead prints the no-effect message; rejected insertion prints success.
         * try_apply_confusion_status uses the nonnegative success test.
         */
        if (set_or_clear_actor_status_slot(
                entity, STATUS_WATER_PROTECT,
                ((get_random_scaled_value(direction & 0xFF) + 4) << 24) >> 24) << 16) {
            if (entity->creature.property_flags & ACTOR_PARTY_MEMBER) {
                display_message_after_actor_name(entity, water_protect_text);
                return;
            }
        } else if (entity->creature.property_flags & ACTOR_PARTY_MEMBER) {
            message_end = get_unused_text_buffer();
            message_start = message_end;
            message_end = expand_text_control_codes(no_effect_target_prefix, message_end);
            message_end = append_entity_display_text(entity, message_end);
            message_end = expand_text_control_codes(no_effect_target_period, message_end);
            clear_byte_and_advance(message_end);
            display_text_with_fullwidth_adjustment(message_start);
        }
    }
}



/* Projects a textured quad and queues it for drawing, or invokes its texture callback. */
void project_textured_quad_or_callback(RotatingEffectQuadBody *quad, ObjectPosition *position, SpriteFrameState *sprite, s16 depth_bias)
{
    ShadedQuadScratch *scratch = SHADED_QUAD_SCRATCH;
    SpriteQuadPacket *packet;
    u32 tex_attr;
    SpritePartCommand *texture;
    SpritePartCallback callback;
    s32 depth_index;
    s32 tex_adjust;
    u8 tex_flags;
    MATRIX view_matrix;

    scratch->ordering_table = &g_game_work.draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->local_matrix.t[0] = position->x.w.i;
    scratch->local_matrix.t[1] = position->y.w.i;
    scratch->local_matrix.t[2] = position->z.w.i;

    packet = g_game_work.draw_buffer->packetCursor;
    g_game_work.draw_buffer->packetCursor = packet + 1;

    sprite->flags |= SPRITE_OFFSCREEN;
    PushMatrix();

    scratch->scale.vx = scratch->scale.vy = scratch->scale.vz = ONE * 2;
    scratch->angles.vx = sprite->angle_x;
    scratch->angles.vz = sprite->angle_z;
    scratch->angles.vy = sprite->angle_y;
    RotMatrix(&scratch->angles, &scratch->local_matrix);
    ReadRotMatrix(&view_matrix);
    CompMatrix(&view_matrix, &scratch->local_matrix, &scratch->composed_matrix);
    ScaleMatrix(&scratch->composed_matrix, &scratch->scale);
    SetTransMatrix(&scratch->composed_matrix);
    SetRotMatrix(&scratch->composed_matrix);

    texture = sprite->source;
    scratch->render_flags = sprite->flags;

    if (!(texture->flags & SPRITE_PART_CALLBACK)) {
        scratch->uv_u_start = texture->data.texture.u0;
        scratch->uv_v_start = texture->data.texture.v0;
        scratch->uv_u_extent = texture->data.texture.width;
        scratch->uv_v_extent = texture->data.texture.height;

        scratch->vertices[0].vx = quad->vertex_x[0];
        scratch->vertices[1].vx = quad->vertex_x[1];
        scratch->vertices[2].vx = quad->vertex_x[2];
        scratch->vertices[3].vx = quad->vertex_x[3];
        scratch->vertices[0].vy = quad->vertex_y[0];
        scratch->vertices[1].vy = quad->vertex_y[1];
        scratch->vertices[2].vy = quad->vertex_y[2];
        scratch->vertices[3].vy = quad->vertex_y[3];
        scratch->vertices[0].vz = quad->vertex_z[0];
        scratch->vertices[1].vz = quad->vertex_z[1];
        scratch->vertices[2].vz = quad->vertex_z[2];
        scratch->vertices[3].vz = quad->vertex_z[3];

        depth_index = RotAverage4(&scratch->vertices[0], &scratch->vertices[1],
                              &scratch->vertices[2], &scratch->vertices[3],
                              &packet->xy0.word, &packet->xy1.word,
                              &packet->xy2.word, &packet->xy3.word,
                              &scratch->depth_cue, &scratch->gte_flag) - depth_bias - 6;
        scratch->ot_index = depth_index;

        if ((u32)depth_index < GPU_ORDER_DEPTH_COUNT) {
            if (
                SPRITE_ON_SCREEN(packet->xy0.parts.x, packet->xy0.parts.y) |
                SPRITE_ON_SCREEN(packet->xy1.parts.x, packet->xy1.parts.y) |
                SPRITE_ON_SCREEN(packet->xy2.parts.x, packet->xy2.parts.y) |
                SPRITE_ON_SCREEN(packet->xy3.parts.x, packet->xy3.parts.y)
                ) {
                setlen(packet, GPU_POLY_FT4_LENGTH);
                packet->color.c.code = GPU_POLY_FT4;
                sprite->flags &= ~SPRITE_OFFSCREEN;

                scratch->uv_u_extent += scratch->uv_u_start;
                if (scratch->uv_u_extent & 0x100) {
                    scratch->uv_u_extent--;
                }
                scratch->uv_v_extent += scratch->uv_v_start;
                if (scratch->uv_v_extent & 0x100) {
                    scratch->uv_v_extent--;
                }
                scratch->uv_v_start <<= 8;
                scratch->uv_v_extent <<= 8;

                tex_adjust = sprite->clut;
                if (tex_adjust) {
                    if (scratch->render_flags & SPRITE_OWN_CLUT) {
                        packet->tex0.halves.attr = tex_adjust;
                    } else {
                        tex_attr = tex_adjust + texture->clut;
                        packet->tex0.halves.attr = tex_attr;
                    }
                } else {
                    packet->tex0.halves.attr = texture->clut;
                }

                packet->tex0.halves.uv = scratch->uv_v_start +
                                          scratch->uv_u_start;
                packet->tex1.halves.uv = scratch->uv_v_start +
                                           scratch->uv_u_extent;

                tex_adjust = sprite->tpage_abr;
                if (tex_adjust) {
                    packet->tex1.halves.attr = tex_adjust +
                                   (texture->tpage & ~BLEND_MASK);
                } else {
                    packet->tex1.halves.attr = texture->tpage;
                }

                packet->tex2.halves.uv = scratch->uv_v_extent +
                                           scratch->uv_u_start;
                packet->tex3.halves.uv = scratch->uv_v_extent +
                                           scratch->uv_u_extent;

                if (packet->xy0.parts.x > packet->xy3.parts.x) {
                    packet->tex1.bytes.u--;
                    packet->tex3.bytes.u--;
                }
                if (packet->xy0.parts.y > packet->xy3.parts.y) {
                    packet->tex2.bytes.v--;
                    packet->tex3.bytes.v--;
                }

                tex_flags = texture->code;
                sprite->color.c.code = tex_flags;
                if (scratch->render_flags & SPRITE_SET_SEMI_TRANS) {
                    sprite->color.c.code = (scratch->render_flags & SPRITE_SEMI_TRANS) ?
                        (tex_flags | GPU_CODE_SEMI_TRANS) : (tex_flags & ~GPU_CODE_SEMI_TRANS);
                }

                packet->color.word = sprite->color.word;
                addPrim(&scratch->ordering_table[scratch->ot_index], packet);
            }
        }
    } else {
        callback = texture->data.callback;
        if (callback != 0) {
            callback(quad, position, sprite, texture);
        }
    }
    PopMatrix();
}

/* Draw the record and then every record chained through each header's chain_next link (the record
 * follows its node header); each node supplies the position and sprite pointers for its record.
 * The chain ends at a null link. */
s32 project_linked_quad_record(RotatingEffectQuadBody *quad, ObjectPosition *position, SpriteFrameState *sprite) {
    ObjectNodeHeader *node;

    for (;;) {
        project_textured_quad_or_callback(quad, position, sprite, 0);
        node = NODE_HEADER(quad)->chain_next;
        if (node == 0) {
            return 0;
        }
        quad = NODE_BODY(node);
        position = node->position;
        sprite = node->sprite;
    }
}
/* Draws a textured spherical mesh and adds its visible quads to the ordering table. */
void draw_textured_sphere_mesh(TexturedSparkSphereBody *mesh, ObjectPosition *position, SpriteFrameState *sprite, u16 depth_bias) {
    MATRIX view_matrix;
    SpritePartCommand *texture;
    s32 column;
    s32 row;
    ShadedQuadScratch *scratch = SHADED_QUAD_SCRATCH;
    GpuContext *page;
    GpuContext *initial_page;
    GpuContext **page_ptr;
    POLY_FT4 *quad;
    s32 column_count;
    s32 row_count;
    s32 latitude_span;
    s32 latitude_offset;
    s32 next_latitude_offset;
    s32 longitude_offset;
    s32 ring_radius;
    s32 next_ring_radius;
    s32 longitude;
    s32 next_longitude;
    s32 latitude;
    s32 next_latitude;
    s32 depth_index;
    s32 clut;
    s32 tpage;
    s32 clut_override;
    s32 tpage_override;
    s32 material_flags;
    s32 screen_y;
    s32 corner_0_visible;
    s32 corner_1_visible;
    s32 corner_2_visible;
    s32 corner_3_visible;
    s32 any_corner_visible;
    s32 last_vertex_z;
    u8 texture_flags;
    u8 draw_flags;

    page_ptr = &g_game_work.draw_buffer;
    initial_page = *page_ptr;
    scratch->ordering_table = &initial_page->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->local_matrix.t[0] = position->x.w.i;
    scratch->local_matrix.t[1] = position->y.w.i;
    scratch->local_matrix.t[2] = position->z.w.i;
    sprite->flags |= SPRITE_OFFSCREEN;
    PushMatrix();
    scratch->scale.vx = scratch->scale.vy = scratch->scale.vz = ONE * 2;
    scratch->angles.vx = sprite->angle_x;
    scratch->angles.vz = sprite->angle_z;
    scratch->angles.vy = sprite->angle_y;
    RotMatrix(&scratch->angles, &scratch->local_matrix);
    ReadRotMatrix(&view_matrix);
    CompMatrix(&view_matrix, &scratch->local_matrix, &scratch->composed_matrix);
    ScaleMatrix(&scratch->composed_matrix, &scratch->scale);
    SetTransMatrix(&scratch->composed_matrix);
    SetRotMatrix(&scratch->composed_matrix);
    texture = sprite->source;
    scratch->render_flags = sprite->flags;
    for (;;) {
        for (row = 0; row < mesh->rows; row++) {
            for (column = 0; column < mesh->columns; column++) {
                scratch->uv_u_start = texture->data.texture.u0;
                scratch->uv_v_start = texture->data.texture.v0;
                scratch->uv_u_extent = texture->data.texture.width;
                page = *page_ptr;
                scratch->uv_v_extent = texture->data.texture.height;
                quad = page->packetCursor;
                page->packetCursor = quad + 1;
                column_count = mesh->columns;
                longitude = (column << 0xC) / column_count;
                latitude_span = -mesh->latitude_span;
                row_count = mesh->rows;
                latitude_offset = (latitude_span * row) / row_count;
                next_latitude_offset = (latitude_span * (row + 1)) / row_count;
                longitude_offset = mesh->longitude_offset;
                next_longitude = ((column + 1) << 0xC) / column_count;
                longitude += longitude_offset;
                latitude = latitude_offset + ANGLE_QUARTER_TURN;
                next_latitude = next_latitude_offset + ANGLE_QUARTER_TURN;
                if (longitude >= 0x1001) {
                    longitude -= 0x1000;
                }
                if (longitude < 0) {
                    longitude += 0x1000;
                }
                next_longitude += longitude_offset;
                if (next_longitude >= 0x1001) {
                    next_longitude -= 0x1000;
                }
                if (next_longitude < 0) {
                    next_longitude += 0x1000;
                }
                ring_radius = ((mesh->radius.v >> 8) * rcos(latitude)) >> 0x14;
                next_ring_radius = ((mesh->radius.v >> 8) * rcos(next_latitude)) >> 0x14;
                scratch->vertices[0].vx = (ring_radius * rsin(longitude)) >> 0xC;
                scratch->vertices[0].vy = (ring_radius * rcos(longitude)) >> 0xC;
                scratch->vertices[0].vz = -(((mesh->radius.v >> 8) * rsin(latitude)) >> 0x14);
                scratch->vertices[1].vx = (ring_radius * rsin(next_longitude)) >> 0xC;
                scratch->vertices[1].vy = (ring_radius * rcos(next_longitude)) >> 0xC;
                scratch->vertices[1].vz = -(((mesh->radius.v >> 8) * rsin(latitude)) >> 0x14);
                scratch->vertices[2].vx = (next_ring_radius * rsin(longitude)) >> 0xC;
                scratch->vertices[2].vy = (next_ring_radius * rcos(longitude)) >> 0xC;
                scratch->vertices[2].vz = -(((mesh->radius.v >> 8) * rsin(next_latitude))
                    >> 0x14);
                scratch->vertices[3].vx = (next_ring_radius * rsin(next_longitude)) >> 0xC;
                scratch->vertices[3].vy = (next_ring_radius * rcos(next_longitude)) >> 0xC;
                last_vertex_z = -(((mesh->radius.v >> 8) * rsin(next_latitude)) >> 0x14);
                depth_index = (RotAverage4(&scratch->vertices[0], &scratch->vertices[1], &scratch->vertices[2],
                    &scratch->vertices[3], (s32 *)&quad->x0, (s32 *)&quad->x1, (s32 *)&quad->x2, (s32 *)&quad->x3,
                    &scratch->depth_cue, (scratch->vertices[3].vz = last_vertex_z, &scratch->gte_flag)) - (s16)depth_bias) - 6;
                scratch->ot_index = depth_index;
                if ((u32)depth_index < GPU_ORDER_DEPTH_LIMIT) {
                    corner_0_visible = 0;
                    if ((u32)(((u16)quad->x0 + 0x20) & 0xFFFF) < 0x181U) {
                        screen_y = (u16)quad->y0 + 0x20;
                        screen_y &= 0xFFFF;
                        corner_0_visible = (u32)screen_y < 0x121U;
                    }
                    corner_1_visible = 0;
                    if ((u32)(((u16)quad->x1 + 0x20) & 0xFFFF) < 0x181U) {
                        screen_y = (u16)quad->y1 + 0x20;
                        screen_y &= 0xFFFF;
                        corner_1_visible = (u32)screen_y < 0x121U;
                    }
                    corner_2_visible = 0;
                    corner_0_visible |= corner_1_visible;
                    if ((u32)(((u16)quad->x2 + 0x20) & 0xFFFF) < 0x181U) {
                        screen_y = (u16)quad->y2 + 0x20;
                        screen_y &= 0xFFFF;
                        corner_2_visible = (u32)screen_y < 0x121U;
                    }
                    corner_3_visible = 0;
                    any_corner_visible = corner_0_visible | corner_2_visible;
                    if ((u32)(((u16)quad->x3 + 0x20) & 0xFFFF) < 0x181U) {
                        screen_y = (u16)quad->y3 + 0x20;
                        screen_y &= 0xFFFF;
                        corner_3_visible = (u32)screen_y < 0x121U;
                    }
                    if ((any_corner_visible | corner_3_visible) != 0) {
                        u32 address_mask;
                        u32 tag_mask;

                        sprite->flags &= ~SPRITE_OFFSCREEN;
                        SetPolyFT4(quad);
                        scratch->uv_u_extent += scratch->uv_u_start;
                        if (scratch->uv_u_extent & 0x100) {
                            scratch->uv_u_extent--;
                        }
                        scratch->uv_v_extent += scratch->uv_v_start;
                        if (scratch->uv_v_extent & 0x100) {
                            scratch->uv_v_extent--;
                        }
                        scratch->uv_v_start = scratch->uv_v_start << 8;
                        scratch->uv_v_extent = scratch->uv_v_extent << 8;
                        clut_override = sprite->clut;
                        if (clut_override != 0) {
                            if (scratch->render_flags & SPRITE_OWN_CLUT) {
                                quad->clut = clut_override;
                            } else {
                                clut = clut_override + texture->clut;
                                quad->clut = clut;
                            }
                        } else {
                            clut = texture->clut;
                            quad->clut = clut;
                        }
                        /* BYTES: The packed UV pair is stored together. Separate members generate two byte stores. */
                        *(u16 *)&quad->u0 = scratch->uv_v_start + scratch->uv_u_start;
                        /* BYTES: The packed UV pair is stored together. Separate members generate two byte stores. */
                        *(u16 *)&quad->u1 = scratch->uv_v_start + scratch->uv_u_extent;
                        tpage_override = sprite->tpage_abr;
                        if (tpage_override != 0) {
                            tpage = tpage_override + (texture->tpage & ~BLEND_MASK);
                        } else {
                            tpage = texture->tpage;
                        }
                        quad->tpage = tpage;
                        /* BYTES: The packed UV pair is stored together. Separate members generate two byte stores. */
                        *(u16 *)&quad->u2 = scratch->uv_v_extent + scratch->uv_u_start;
                        /* BYTES: The packed UV pair is stored together. Separate members generate two byte stores. */
                        *(u16 *)&quad->u3 = scratch->uv_v_extent + scratch->uv_u_extent;
                        if (quad->x0 > quad->x3) {
                            quad->u1--;
                            quad->u3--;
                        }
                        if (quad->y0 > quad->y3) {
                            quad->v2--;
                            quad->v3--;
                        }
                        texture_flags = texture->code;
                        sprite->color.c.code = texture_flags;
                        material_flags = scratch->render_flags;
                        if (material_flags & SPRITE_SET_SEMI_TRANS) {
                            if (material_flags & SPRITE_SEMI_TRANS) {
                                draw_flags = texture_flags | GPU_CODE_SEMI_TRANS;
                                sprite->color.c.code = draw_flags;
                            } else {
                                draw_flags = texture_flags & ~GPU_CODE_SEMI_TRANS;
                                sprite->color.c.code = draw_flags;
                            }
                        }
                        address_mask = 0x00FFFFFF;
                        tag_mask = 0xFF000000;
                        /* BYTES: Color and command are written together. Separate members generate four byte stores. */
                        *(s32 *)&quad->r0 = sprite->color.word;
                        addPrim(&scratch->ordering_table[scratch->ot_index], quad);
                    }
                }
            }
        }
        if ((s8)texture->flags < 0) {
            break;
        }
        texture++;
    }
    PopMatrix();
}

/* Draw the record and then every record chained through each header's chain_next link (the record
 * follows its node header); each node supplies the position and sprite pointers for its record.
 * The chain ends at a null link. */
s32 draw_chained_sphere_meshes(TexturedSparkSphereBody *mesh, ObjectPosition *position, SpriteFrameState *sprite) {
    ObjectNodeHeader *node;

    for (;;) {
        draw_textured_sphere_mesh(mesh, position, sprite, 0);
        node = NODE_HEADER(mesh)->chain_next;
        if (node == 0) {
            return 0;
        }
        mesh = NODE_BODY(node);
        position = node->position;
        sprite = node->sprite;
    }
}


/* Draws a chain of points as translucent additive dots, their color scaled by the intensity. */
s32 project_colored_point(TerrainSeekingPointBody *render_data, ObjectPosition *position, SpriteFrameState *unused_sprite)
{
    GpuContext **context_slot;
    SpriteQuadScratch *scratch;
    GpuContext *context;
    PointPacket *point_packet;
    DR_MODE *mode_packet;
    ObjectNodeHeader *next_node;
    u8 blue;
    u32 depth_index;

    context = g_game_work.draw_buffer;
    context_slot = &g_game_work.draw_buffer;
    scratch = SPRITE_SCRATCH;
    scratch->packet_cursor = context->packetCursor;
    scratch->ordering_table = &context->orderTag[GPU_ORDER_DEPTH_BASE];
    do {
        point_packet = scratch->packet_cursor;
        scratch->position.vx = position->x.w.i;
        scratch->position.vy = position->y.w.i;
        scratch->position.vz = position->z.w.i;
        scratch->packet_cursor = point_packet + 1;

        depth_index = RotTransPers(&scratch->position, &point_packet->xy, &scratch->depth_cue,
                                   &scratch->gte_flag);
        scratch->sort_depth = depth_index;
        if (depth_index < GPU_ORDER_DEPTH_LIMIT) {

            point_packet->color.word = render_data->color;
            point_packet->color.c.r = ((point_packet->color.c.r * render_data->intensity) /
                                      render_data->divisor);
            point_packet->color.c.g = ((point_packet->color.c.g * render_data->intensity) /
                                      render_data->divisor);
            blue = (point_packet->color.c.b * render_data->intensity) /
                        render_data->divisor;
            setlen(point_packet, GPU_TILE_1_LENGTH);
            point_packet->color.c.code = GPU_TILE_1 | GPU_CODE_SEMI_TRANS;
            point_packet->color.c.b = blue;

            addPrim(&scratch->ordering_table[scratch->sort_depth], point_packet);

            mode_packet = scratch->packet_cursor;
            scratch->packet_cursor = mode_packet + 1;
            SetDrawMode(mode_packet, 0, 0, GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0) & 0xFFFF, 0);

            addPrim(&scratch->ordering_table[scratch->sort_depth], mode_packet);
        }

        next_node = NODE_HEADER(render_data)->chain_next;
        render_data = NODE_BODY(next_node);
        if (next_node == 0) {
            break;
        }
        position = next_node->position;
    } while (1);
    (*context_slot)->packetCursor = scratch->packet_cursor;
    return 0;
}

/* Moves a fading point by its Z velocity while it is above the ground, and removes it once faded out. */
void advance_point_effect_toward_terrain(TerrainSeekingPointBody *body, ObjectPosition *position)
{
    sphere_particle_effect_updated = 1;
    if (position->z.w.i < sample_terrain_surface_height(position->x.w.i, position->y.w.i, position->z.w.i + 2)) {
        position->z.v += body->z_velocity;
    }

    body->intensity -= 4;
    if (body->intensity <= 0) {
        NODE_MARK_REMOVE(body);
    }
}


/* Spawn and initialize an effect at a randomly offset position relative to the source. */
void create_terrain_seeking_point_effect(
    ObjectNodeHeader *source_obj,
    s32 property_34,
    s32 property_28,
    s16 property_52,
    s16 x_offset,
    s16 y_offset,
    s16 z_offset)
{
    TerrainSeekingPointBody *body;
    ObjectNodeHeader *effect_obj;
    u16 jitter;
    u16 effect_pos;

    effect_obj = allocate_list_node(NODE_WITH_PLAIN_SPRITE | NODE_EVICTABLE, &source_obj->next);
    if (effect_obj != NULL) {
        effect_obj->update_callback = advance_point_effect_toward_terrain;
        jitter = rand() & 0x1F;
        effect_pos = source_obj->position->x.w.i + jitter;
        effect_pos += x_offset - 0x10;
        effect_obj->position->x.w.i = effect_pos;

        jitter = rand() & 0x1F;
        effect_pos = source_obj->position->y.w.i + jitter;
        effect_pos += y_offset - 0x10;
        effect_obj->position->y.w.i = effect_pos;

        jitter = rand() & 0x1F;
        body = NODE_BODY(effect_obj);
        effect_pos = source_obj->position->z.w.i + jitter;
        effect_pos += z_offset - 0x10;
        effect_obj->position->z.w.i = effect_pos;
        body->direction = property_34;
        body->intensity = property_52;
        body->divisor = property_52;
        register_node(effect_obj, project_colored_point);
        body->z_velocity = rand() + 0x10000;
        body->color = property_28;
    }
}



/* Runs a textured spark sphere: it widens, shrinks, throws out 32 sparks, then fades and is removed. */
void update_dewall_sphere_effect(TexturedSparkSphereBody *p, ObjectPosition *unused_position, SpriteFrameState *sprite)
{
    s16 old;
    s16 h0;
    s16 h1;
    s32 i;
    s32 color;
    s32 r0;
    s32 r1;
    s32 r2;
    s32 r3;
    s32 velocity;

    sphere_particle_effect_updated = 1;

    switch (p->mode) {
    case 0:
        h0 = p->current_radius;
        p->radius.w.frac = 0;
        p->radius.w.i = h0;
        old = p->sprite_source.u0; p->sprite_source.u0 += 2;
        if ((u8)(old + 2) >= 0xE0) {
            p->sprite_source.u0 = old - 0x1E;
        }
        p->latitude_span += 0x28;
        if (p->latitude_span < 0x800) {
            return;
        }
        p->latitude_span = 0x800; p->mode++;
        return;

    case 1:
        old = p->sprite_source.u0; p->sprite_source.u0 += 2;
        if ((u8)(old + 2) >= 0xE0) {
            p->sprite_source.u0 = old - 0x1E;
        }
        p->timer++;
        if (p->timer >= 11) {
            p->timer = 0; p->mode++;
        }
        h1 = p->current_radius;
        p->radius.w.frac = 0;
        p->velocity = 0;
        p->acceleration = -0x900;
        p->radius.w.i = h1;
        return;

    case 2:
        old = p->sprite_source.u0; p->sprite_source.u0 += 2;
        if ((u8)(old + 2) >= 0xE0) {
            p->sprite_source.u0 = old - 0x1E;
        }
        if (p->radius.w.i < 31) {
            p->timer = 0; p->mode++;
            return;
        }
        velocity = p->velocity + p->acceleration;
        p->radius.v += velocity;
        p->velocity = velocity;
        p->current_radius = p->radius.w.i;
        return;

    case 3:
        old = p->sprite_source.u0; p->sprite_source.u0 += 2;
        if ((u8)(old + 2) >= 0xE0) {
            p->sprite_source.u0 = old - 0x1E;
        }
        p->timer++;
        if (p->timer >= 31) {
            p->timer = 0; p->mode++;
            return;
        }
        return;

    case 4:
        p->sprite_source = spark_burst_sprite_source;
        sprite->source = &p->sprite_source;
        p->timer = 0; p->mode++;
        p->spell->burst_started = 1;

        for (i = 0; i < 0x20; i++) {
            r0 = (rand() & 0xFF) | 0x80;
            r1 = (s16)((rand() & 0x7F) - 0x40);
            r2 = (s16)((rand() & 0x7F) - 0x40);
            r3 = (rand() & 0x3F) - 0x60;
            color = 0xE04040;
            create_terrain_seeking_point_effect(NODE_HEADER(p), 0, color, r0, r1, r2, r3);
        }
        return;

    case 5:
        p->timer++;
        if (p->timer >= 16) {
            p->timer = 0; p->mode++;
            return;
        }
        return;

    case 6:
        if (sprite->color.c.r >= 5) {
            sprite->color.c.r -= 5;
            sprite->color.c.g -= 5;
            sprite->color.c.b -= 5;
        }
        if (sprite->color.c.r < 6) {
            p->timer = 0; p->mode++;
            return;
        }
        return;

    case 7:
        p->timer--;
        if (p->timer > 0) {
            return;
        }
        NODE_MARK_REMOVE(p);
        return;
    default:
        return;
    }
}



/* spell.phase of the spell that protects its target from water. */
enum WaterProtectSpellPhase {
    WATER_PROTECT_BEGIN = 0, /* set colour, size and direction */
    WATER_PROTECT_AT_CASTER = 1, /* stay at the caster until it lets the spell go, then aim */
    WATER_PROTECT_FLY = 2, /* fly to the target; at a wall or without a target go to the end */
    WATER_PROTECT_ARRIVE = 3, /* create the sphere at the target */
    WATER_PROTECT_SPLASH = 4, /* fade and throw particles for 30 ticks */
    WATER_PROTECT_WAIT_BURST = 5, /* wait for the end of the burst */
    WATER_PROTECT_TINT_TARGET = 6, /* tint the target and back, then set the status */
    WATER_PROTECT_FINISH = 7, /* wait until no particle was updated, then remove */
};

/* Update the effect quad, copy its position and color, and flag completion based on owner state. */
void update_effect_quad_and_completion(RotatingEffectQuadBody *effect, ObjectPosition *position_out, SpriteFrameState *sprite) {
    s32 y_factor;
    s16 next_angle;
    u16 angle;
    TargetParticleStatusSpellBody *owner;

    owner = effect->owner;
    sphere_particle_effect_updated = 1;
    if (owner->quad_marker == 0x37) {
        effect->vertex_x[0] =
            (effect->radius *
                   rcos(effect->angle)) >> 12;
        y_factor = rsin(effect->angle);
        effect->vertex_y[0] = (effect->radius * y_factor) >> 12;
        effect->vertex_z[0] = 0;
        effect->vertex_x[1] = effect->vertex_x[0] + 0x10;
        effect->vertex_x[2] = effect->vertex_x[0];
        effect->vertex_x[3] = effect->vertex_x[0] + 0x10;
        effect->vertex_y[1] = effect->vertex_y[0];
        effect->vertex_y[2] = effect->vertex_y[0];
        effect->vertex_y[3] = effect->vertex_y[0];
        effect->vertex_z[1] = effect->vertex_z[0];
        effect->vertex_z[2] = effect->vertex_z[0] + 0x10;
        effect->vertex_z[3] = effect->vertex_z[0] + 0x10;
        position_out->x.v = effect->source_position->x.v;
        position_out->y.v = effect->source_position->y.v;
        position_out->z.v = effect->source_position->z.v;
        sprite->color.c.r = effect->source_sprite->color.c.r;
        sprite->color.c.g = effect->source_sprite->color.c.g;
        sprite->color.c.b = effect->source_sprite->color.c.b;
        angle = effect->angle;
        next_angle = angle - 0x64;
        effect->angle = next_angle;
        if (next_angle < 0) {
            effect->angle = next_angle + ANGLE_FULL_TURN;
        }
        if (owner->spell.phase < WATER_PROTECT_WAIT_BURST) {
            return;
        }
    }
    (NODE_HEADER(effect)->flags) |= NODE_REMOVE;
    object_flag_block.flags |= OBJECT_REMOVE_PENDING;
}





/* These resident data/code addresses are not present in the catalog for this
 * cold overlay row; the binds retain real link-resolved symbols. */

const EffectDirectionOffsets textured_quad_octant_offsets = {{ {8, 0}, {8, 8}, {0, 8}, {-8, 8}, {-8, 0}, {-8, -8}, {0, -8}, {8, -8} }};

/* Moves an effect toward its target, emits particles, changes target colors, and applies a timed status. */
void update_dewall_spell(TargetParticleStatusSpellBody *effect, ObjectPosition *motion, SpriteFrameState *sprite)
{
    SVECTOR delta;
    EffectDirectionOffsets copy;
    ActorRecord *obj;
    ObjectNodeHeader *caster_node;
    ObjectPosition *caster_position;
    ObjectPosition *target_position;
    void *particle;
    void *node;
    SpriteFrameState *work;
    ObjectPosition *dst;
    u32 state;
    s16 old_count;
    s16 count;
    s32 result;
    s32 value;
    s32 i;
    s32 setup;
    u16 z_value;
    ObjectNodeHeader *second_spawn;
    TexturedSparkSphereBody *sphere;
    ActorRecord *target_actor;
    s32 seen;

    obj = effect->spell.caster;
    copy = textured_quad_octant_offsets;
    state = effect->spell.phase;
    caster_node = NODE_HEADER(obj);
    caster_position = caster_node->position;
    switch (state) {
    case WATER_PROTECT_BEGIN:
        setup = COLOR_NEUTRAL;
        sprite->color.word = setup;
        setup = ONE;
        sprite->scale_x = sprite->scale_y = setup;
        effect->sprite_part = animated_effect_sprite_source;
        sprite->source = &effect->sprite_part;
        (&sphere_particle_effect_updated)[0] = 1;
        effect->direction = FACING_DIRECTION(obj->creature.facing);
        effect->spell.phase++;
    /* fallthrough */
    case WATER_PROTECT_AT_CASTER:
        if (get_sprite_attachment_vector(caster_node->sprite->source,
                caster_node->sprite, &delta, 0) == NULL) {
            if (!(caster_node->sprite->flags & SPRITE_OFFSCREEN)) {
                return;
            }
        }
        motion->x.w.i = caster_position->x.w.i;
        motion->y.w.i = caster_position->y.w.i;
        z_value = caster_position->z.w.i;
        motion->z.w.i = z_value;
        if (!(caster_node->sprite->flags & SPRITE_OFFSCREEN)) {
            motion->x.w.i += delta.vx;
            motion->y.w.i += delta.vy;
            motion->z.w.i += delta.vz;
        } else {
L0_adjust_z:
                                       /* This separate branch for z is written this way to match the original. */
            motion->z.w.i = z_value - 0x40;
        }
        if (!(*effect->spell.context & ACTION_SPELL_RELEASED)) {
            return;
        }
        if (!(effect->render_flags & 4U)) {
            register_node(NODE_HEADER(effect), project_sprite_chain);
            sprite->tpage_abr = BLEND_ADD;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            effect->render_flags |= 4;
        }
        if (obj->creature.target != 0) {
            SpriteFrameState *resident_work;
            target_position = NODE_HEADER(obj->creature.target)->position;
            effect->dest_x = target_position->x.w.i;
            effect->dest_y = target_position->y.w.i;
            effect->dest_z = target_position->z.w.i - entity_height_offsets[obj->creature.target->creature.species] - 0x60;
            resident_work = NODE_HEADER(obj)->sprite;
            effect->front_tile_x = resident_work->tile_x +
                dir_step_x[effect->direction];
            effect->front_tile_y = resident_work->tile_y +
                dir_step_y[effect->direction];
            target_position = NODE_HEADER(obj->creature.target)->position;
            if (obj->creature.target_tile_x != resident_work->tile_x) {
                effect->travel_ticks = abs(motion->x.w.i - target_position->x.w.i) /
                    abs(copy.entries[effect->direction].x);
            } else {
                effect->travel_ticks = abs(motion->y.w.i - target_position->y.w.i) /
                    abs(copy.entries[effect->direction].y);
            }
        } else {
            effect->travel_ticks = 0x80;
            effect->dest_x = motion->x.w.i +
                copy.entries[effect->direction].x * effect->travel_ticks;
            effect->dest_y = motion->y.w.i +
                copy.entries[effect->direction].y * effect->travel_ticks;
            effect->dest_z = obj->creature.ground_height - 0x50;
        }
        motion->velocity_x.v = copy.entries[effect->direction].x << 16;
        motion->velocity_y.v = copy.entries[effect->direction].y << 16;
        motion->velocity_z.v =
            ((effect->dest_z << 16) - motion->z.v) /
            effect->travel_ticks;
        effect->phase_timer = 0;
        effect->quad_marker = 55;
        effect->spell.phase++;
        for (i = 0; i < 8; i++) {
            ObjectNodeHeader *spawn;
            spawn = allocate_flagged_object_node(NODE_WITH_SPRITE);
            if (spawn != 0) {
                s32 scale;
                s32 alpha;
                RotatingEffectQuadBody *quad;

                particle = NODE_BODY(spawn);
                quad = particle;
                quad->source_actor = obj;
                quad->source_position = motion;
                quad->source_sprite = sprite;
                quad->owner = effect;
                spawn->update_callback = update_effect_quad_and_completion;
                register_node(spawn, project_linked_quad_record);
                work = spawn->sprite;
                work->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                work->tpage_abr = BLEND_ADD;
                dst = spawn->position;
                quad->radius = (rand() & 7) + 12;
                quad->angle = rand() & ANGLE_MASK;
                work->angle_x = (rand() & 0xFF) << 4;
                work->angle_y = (rand() & 0xFF) << 4;
                work->angle_z = (rand() & 0xFF) << 4;
                value = rcos(quad->angle);
                dst->x.v = (quad->radius * value) << 4;
                value = rsin(quad->angle);
                dst->y.v = (quad->radius * value) << 4;
                dst->z.w.i = motion->z.w.i;
                work = spawn->sprite;
                scale = ONE;
                work->scale_x = work->scale_y = scale;
                alpha = COLOR_NEUTRAL_LEVEL;
                work->color.c.r = work->color.c.g = work->color.c.b = alpha;
                quad->sprite_source = animated_effect_burst_sprite_source;
                work->source = &quad->sprite_source;
            }
            if (i < 8) {
                continue;
            }
        }
        return;

    case WATER_PROTECT_FLY:
        if (effect->flicker_phase == 0) {
            effect->flicker_phase = 1;
            effect->sprite_part.u0 += 0x18;
        } else {
            effect->sprite_part.u0 -= 0x18;
            effect->flicker_phase = 0;
        }
        result = is_over_floor_gap_without_target(motion->x.w.i, motion->y.w.i,
                               motion->z.w.i, obj->creature.target);
        if (result == 0) {
            node = obj->creature.target;
            if (node == 0) {
                sprite->color.c.r -= 4;
                sprite->color.c.g -= 4;
                sprite->color.c.b -= 4;
                if (sprite->color.c.r == 0) {
                    effect->travel_ticks = 1;
                }
            }
            count = --effect->travel_ticks;
            if (count > 0) {
                goto L1_calc;
            }
            if (obj->creature.target != 0) {
                effect->spell.phase = WATER_PROTECT_ARRIVE;
                effect->phase_timer = 0;
                target_position = NODE_HEADER(obj->creature.target)->position;
                motion->x.w.i = target_position->x.w.i;
                motion->y.w.i = target_position->y.w.i;
                motion->z.w.i = effect->dest_z;
                play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
                return;
            }
        }
        effect->spell.phase = WATER_PROTECT_FINISH;
        effect->phase_timer = 0;
        sprite->color.c.b = 0;
        sprite->color.c.g = 0;
        sprite->color.c.r = 0;
        return;

L1_calc:
        motion->velocity_x.v =
            ((effect->dest_x << 16) - motion->x.v) / count;
        motion->velocity_y.v =
            ((effect->dest_y << 16) - motion->y.v) /
            effect->travel_ticks;
        motion->velocity_z.v =
            ((effect->dest_z << 16) - motion->z.v) /
            effect->travel_ticks;
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        return;

    case WATER_PROTECT_ARRIVE:
        if (effect->flicker_phase == 0) {
            effect->flicker_phase = 1;
            effect->sprite_part.u0 += 0x18;
        } else {
            effect->sprite_part.u0 -= 0x18;
            effect->flicker_phase = 0;
        }
        second_spawn = allocate_flagged_object_node(NODE_WITH_SPRITE);
        if (second_spawn != 0) {
            particle = NODE_BODY(second_spawn);
            sphere = particle;
            sphere->timer = 0;
            sphere->owner = obj;
            sphere->target = obj->creature.target;
            sphere->spell = effect;
            sphere->columns = 0x0C;
            sphere->rows = 8;
            sphere->latitude_span = 0;
            sphere->longitude_offset = 0;
            sphere->unk_12 = 0;
            sphere->unk_1C = 0;
            sphere->current_radius = 0x40;
            target_position = NODE_HEADER(obj->creature.target)->position;
            second_spawn->update_callback = update_dewall_sphere_effect;
            register_node(second_spawn, draw_chained_sphere_meshes);
            work = second_spawn->sprite;
            work->tpage_abr = BLEND_ADD;
            work->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            dst = second_spawn->position;
            dst->x.v = target_position->x.v;
            dst->y.v = target_position->y.v;
            target_actor = obj->creature.target;
            dst->z.v = target_position->z.v -
                (entity_height_offsets[target_actor->creature.species] << 15);
            work = second_spawn->sprite;
            work->scale_x = work->scale_y = ONE;
            work->color.c.r = work->color.c.g = work->color.c.b = COLOR_NEUTRAL_LEVEL;
            sphere->sprite_source = animated_effect_target_sprite_source;
            work->source = &sphere->sprite_source;
        }
        effect->spell.phase = WATER_PROTECT_SPLASH;
        effect->phase_timer = 0;
        return;

    case WATER_PROTECT_SPLASH:
        effect->phase_timer++;
        if (effect->phase_timer < 30) {
            sprite->color.c.r = ((30 - effect->phase_timer) * 0x80) / 30;
            sprite->color.c.g = ((30 - effect->phase_timer) * 0x80) / 30;
            sprite->color.c.b = ((30 - effect->phase_timer) * 0xE0) / 30;
            if (effect->flicker_phase == 0) {
                effect->flicker_phase = 1;
                effect->sprite_part.u0 += 0x18;
            } else {
                effect->sprite_part.u0 -= 0x18;
                effect->flicker_phase = 0;
            }
            i = 0;
            while (1) {
                value = rand();
                create_terrain_seeking_point_effect(NODE_HEADER(effect), effect->direction, 0x00E02020, (value & 0xFF) | 0x80, 0,
                    0, 0);
                i++;
                if (i >= 4) {
                    return;
                }
            }
        }
        effect->spell.phase++;
        effect->phase_timer = 0;
        sprite->flags |= SPRITE_HIDDEN;
        return;

    case WATER_PROTECT_WAIT_BURST:
        if (effect->burst_started == 0) {
            return;
        }
        effect->phase_timer = 0;
        effect->spell.phase++;
        return;

    case WATER_PROTECT_TINT_TARGET:
    {
        ActorRecord *tail_node;
        ActorRecord *fade_node;
        SpriteFrameState *fade_entry;
        effect->phase_timer++;
        fade_node = obj->creature.target;
        fade_node->creature.state_flags |= ACTOR_NO_STATUS_TINT;
        fade_entry = NODE_HEADER(fade_node)->sprite;
        if (effect->phase_timer >= 36) {
            fade_entry->color.c.r += 2;
            fade_entry->color.c.g += 2;
            fade_entry->color.c.b -= 3;
        } else {
            fade_entry->color.c.r -= 2;
            fade_entry->color.c.g -= 2;
            fade_entry->color.c.b += 3;
        }
        if (effect->phase_timer < 71) {
            return;
        }
        tail_node = obj->creature.target;
        tail_node->creature.state_flags &= ~ACTOR_NO_STATUS_TINT;
        fade_entry = NODE_HEADER(tail_node)->sprite;
        fade_entry->color.c.r = fade_entry->color.c.g = fade_entry->color.c.b = COLOR_NEUTRAL_LEVEL;
        apply_water_protect_status(obj->creature.target, effect->spell.variant, obj);
        effect->phase_timer = 13;
        effect->spell.phase++;
        return;
    }

    case WATER_PROTECT_FINISH:
        old_count = effect->phase_timer++;
        if (old_count < 15) {
            return;
        }
        seen = (&sphere_particle_effect_updated)[0];
        effect->phase_timer = old_count;
        if (seen == 0) {
            g_dungeon_status.active_actor = 0;
            NODE_MARK_REMOVE(effect);
            return;
        }
        (&sphere_particle_effect_updated)[0] = 0;
        return;
    }

}
