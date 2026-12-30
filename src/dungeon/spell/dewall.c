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
#include "dungeon/spell/dewall.h"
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
#include "dungeon/effect/sprite/unaligned_direction_steps.h"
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

enum {
    SPARK_SPHERE_UNFURL = 0,
    SPARK_SPHERE_HOLD_OPEN = 1,
    SPARK_SPHERE_CONTRACT = 2,
    SPARK_SPHERE_HOLD_SMALL = 3,
    SPARK_SPHERE_BURST = 4,
    SPARK_SPHERE_HOLD_BURST = 5,
    SPARK_SPHERE_FADE = 6,
    SPARK_SPHERE_REMOVE = 7
};

void (*const dewall_entry)(TargetParticleStatusSpellBody *, ObjectPosition *, SpriteFrameState *) = update_dewall_spell;

/* Gives the target water protection for some turns unless its mirror catches the spell. Party members get a
 * message. */
void apply_water_protect_status(ActorRecord *entity, s32 variant, ActorRecord *caster) {
    void *message_start;
    void *message_end;

    if (try_reflect_spell_with_mirror(entity, ACTOR_ELEMENT_WATER, caster) == 0) {
        /*
         * BUG: set_or_clear_actor_status_slot returns a slot index (0..3), or -1 on
         * failure. Testing it as nonzero misreports slot 0 as failure and -1 as success.
         * Slot-0 success instead prints the no-effect message; rejected insertion prints success.
         * try_apply_confusion_status uses the nonnegative success test.
         */
        if (set_or_clear_actor_status_slot(entity, STATUS_WATER_PROTECT,
                                           ((get_random_scaled_value(variant & 0xFF) + 4) << 24) >> 24)
            << 16) {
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

/* Projects a textured quad and queues it for drawing, or calls its sprite part callback. */
void project_textured_quad_or_callback(RotatingEffectQuadBody *quad, ObjectPosition *position, SpriteFrameState *sprite,
                                       s16 depth_bias) {
    ShadedQuadScratch *scratch = SHADED_QUAD_SCRATCH;
    SpriteQuadPacket *packet;
    u32 combined_clut;
    SpritePartCommand *part;
    SpritePartCallback callback;
    s32 depth_index;
    s32 sprite_clut;
    s32 blend_override;
    u8 primitive_code;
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

    part = sprite->source;
    scratch->render_flags = sprite->flags;

    if (!(part->flags & SPRITE_PART_CALLBACK)) {
        scratch->uv_u_start = part->data.texture.u0;
        scratch->uv_v_start = part->data.texture.v0;
        scratch->uv_u_extent = part->data.texture.width;
        scratch->uv_v_extent = part->data.texture.height;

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

        depth_index = RotAverage4(&scratch->vertices[0], &scratch->vertices[1], &scratch->vertices[2],
                                  &scratch->vertices[3], &packet->xy0.word, &packet->xy1.word, &packet->xy2.word,
                                  &packet->xy3.word, &scratch->depth_cue, &scratch->gte_flag) -
                      depth_bias - 6;
        scratch->ot_index = depth_index;

        if ((u32)depth_index < GPU_ORDER_DEPTH_COUNT) {
            if (
                SPRITE_ON_SCREEN(packet->xy0.parts.x, packet->xy0.parts.y) |
                SPRITE_ON_SCREEN(packet->xy1.parts.x, packet->xy1.parts.y) |
                SPRITE_ON_SCREEN(packet->xy2.parts.x, packet->xy2.parts.y) |
                SPRITE_ON_SCREEN(packet->xy3.parts.x, packet->xy3.parts.y)) {
                setlen(packet, GPU_POLY_FT4_LENGTH);
                packet->color.c.cd = GPU_POLY_FT4;
                sprite->flags &= ~SPRITE_OFFSCREEN;

                scratch->uv_u_extent += scratch->uv_u_start;
                if (scratch->uv_u_extent & SPRITE_UV_OVERFLOW_BIT) {
                    scratch->uv_u_extent--;
                }
                scratch->uv_v_extent += scratch->uv_v_start;
                if (scratch->uv_v_extent & SPRITE_UV_OVERFLOW_BIT) {
                    scratch->uv_v_extent--;
                }
                scratch->uv_v_start <<= SPRITE_UV_COMPONENT_BITS;
                scratch->uv_v_extent <<= SPRITE_UV_COMPONENT_BITS;

                sprite_clut = sprite->clut;
                if (sprite_clut) {
                    if (scratch->render_flags & SPRITE_OWN_CLUT) {
                        packet->tex0.halves.attr = sprite_clut;
                    } else {
                        combined_clut = sprite_clut + part->clut;
                        packet->tex0.halves.attr = combined_clut;
                    }
                } else {
                    packet->tex0.halves.attr = part->clut;
                }

                packet->tex0.halves.uv = scratch->uv_v_start +
                                         scratch->uv_u_start;
                packet->tex1.halves.uv = scratch->uv_v_start +
                                         scratch->uv_u_extent;

                blend_override = sprite->tpage_abr;
                if (blend_override) {
                    packet->tex1.halves.attr = blend_override +
                                               (part->tpage & ~BLEND_MASK);
                } else {
                    packet->tex1.halves.attr = part->tpage;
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

                primitive_code = part->code;
                sprite->color.c.cd = primitive_code;
                if (scratch->render_flags & SPRITE_SET_SEMI_TRANS) {
                    sprite->color.c.cd = (scratch->render_flags & SPRITE_SEMI_TRANS)
                                             ? (primitive_code | GPU_CODE_SEMI_TRANS)
                                             : (primitive_code & ~GPU_CODE_SEMI_TRANS);
                }

                packet->color.word = sprite->color.word;
                addPrim(&scratch->ordering_table[scratch->ot_index], packet);
            }
        }
    } else {
        callback = part->data.callback;
        if (callback != NULL) {
            callback(quad, position, sprite, part);
        }
    }
    PopMatrix();
}

/* Draws this quad, then every quad chained to its node by chain_next, each with its own node's position and sprite. */
s32 project_linked_quad_record(RotatingEffectQuadBody *quad, ObjectPosition *position, SpriteFrameState *sprite) {
    ObjectNodeHeader *node;

    for (;;) {
        project_textured_quad_or_callback(quad, position, sprite, 0);
        node = NODE_HEADER(quad)->chain_next;
        if (node == NULL) {
            return 0;
        }
        quad = NODE_BODY(node);
        position = node->position;
        sprite = node->sprite;
    }
}
#define SET_SPHERE_VERTEX(point, body, ring, lat, lon) {                     \
    (point).vx = ((ring) * rsin(lon)) >> SPHERE_TRIG_SHIFT;                  \
    (point).vy = ((ring) * rcos(lon)) >> SPHERE_TRIG_SHIFT;                  \
    (point).vz = -((((body)->radius.v >> SPHERE_RADIUS_SHIFT) * rsin(lat))   \
                    >> SPHERE_PRODUCT_SHIFT);                                \
}

#define SET_SPHERE_UV_END(extent, start) {                                   \
    (extent) += (start);                                                     \
    if ((extent) & SPHERE_UV_CARRY) {                                        \
        (extent)--;                                                          \
    }                                                                        \
}

/* Draws a textured spherical mesh and adds its visible quads to the ordering table. */
void draw_textured_sphere_mesh(TexturedSparkSphereBody *mesh, ObjectPosition *position, SpriteFrameState *sprite,
                               u16 depth_bias) {
    MATRIX view_matrix;
    SpritePartCommand *texture;
    s32 column;
    s32 row;
    ShadedQuadScratch *scratch = SHADED_QUAD_SCRATCH;
    GpuContext *page;
    GpuContext *initial_page;
    GpuContext **page_ptr;
    SpriteQuadPacket *quad;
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
    s32 sprite_clut;
    s32 blend_override;
    s32 render_flags;
    u8 primitive_code;
    u8 sprite_code;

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
                longitude = (column * ANGLE_FULL_TURN) / column_count;
                latitude_span = -mesh->latitude_span;
                row_count = mesh->rows;
                latitude_offset = (latitude_span * row) / row_count;
                next_latitude_offset = (latitude_span * (row + 1)) / row_count;
                longitude_offset = mesh->longitude_offset;
                next_longitude = ((column + 1) * ANGLE_FULL_TURN) / column_count;
                longitude += longitude_offset;
                latitude = latitude_offset + ANGLE_QUARTER_TURN;
                next_latitude = next_latitude_offset + ANGLE_QUARTER_TURN;
                if (longitude > ANGLE_FULL_TURN) {
                    longitude -= ANGLE_FULL_TURN;
                }
                if (longitude < 0) {
                    longitude += ANGLE_FULL_TURN;
                }
                next_longitude += longitude_offset;
                if (next_longitude > ANGLE_FULL_TURN) {
                    next_longitude -= ANGLE_FULL_TURN;
                }
                if (next_longitude < 0) {
                    next_longitude += ANGLE_FULL_TURN;
                }

                ring_radius = ((mesh->radius.v >> SPHERE_RADIUS_SHIFT) * rcos(latitude)) >> SPHERE_PRODUCT_SHIFT;
                next_ring_radius =
                    ((mesh->radius.v >> SPHERE_RADIUS_SHIFT) * rcos(next_latitude)) >> SPHERE_PRODUCT_SHIFT;
                SET_SPHERE_VERTEX(scratch->vertices[0], mesh, ring_radius,
                                  latitude, longitude);
                SET_SPHERE_VERTEX(scratch->vertices[1], mesh, ring_radius,
                                  latitude, next_longitude);
                SET_SPHERE_VERTEX(scratch->vertices[2], mesh, next_ring_radius,
                                  next_latitude, longitude);
                SET_SPHERE_VERTEX(scratch->vertices[3], mesh, next_ring_radius,
                                  next_latitude, next_longitude);

                depth_index = RotAverage4(&scratch->vertices[0], &scratch->vertices[1], &scratch->vertices[2],
                                          &scratch->vertices[3], &quad->xy0.word, &quad->xy1.word, &quad->xy2.word,
                                          &quad->xy3.word, &scratch->depth_cue, &scratch->gte_flag) -
                              (s16)depth_bias - SPHERE_DEPTH_OFFSET;
                scratch->ot_index = depth_index;
                if ((u32)depth_index < GPU_ORDER_DEPTH_LIMIT) {
                    if (SPRITE_ON_SCREEN(quad->xy0.parts.x, quad->xy0.parts.y) |
                        SPRITE_ON_SCREEN(quad->xy1.parts.x, quad->xy1.parts.y) |
                        SPRITE_ON_SCREEN(quad->xy2.parts.x, quad->xy2.parts.y) |
                        SPRITE_ON_SCREEN(quad->xy3.parts.x, quad->xy3.parts.y)) {
                        sprite->flags &= ~SPRITE_OFFSCREEN;
                        SetPolyFT4((POLY_FT4 *)quad);
                        SET_SPHERE_UV_END(scratch->uv_u_extent, scratch->uv_u_start);
                        SET_SPHERE_UV_END(scratch->uv_v_extent, scratch->uv_v_start);
                        scratch->uv_v_start <<= SPRITE_UV_COMPONENT_BITS;
                        scratch->uv_v_extent <<= SPRITE_UV_COMPONENT_BITS;

                        sprite_clut = sprite->clut;
                        if (sprite_clut != 0) {
                            if (scratch->render_flags & SPRITE_OWN_CLUT) {
                                quad->tex0.halves.attr = sprite_clut;
                            } else {
                                clut = sprite_clut + texture->clut;
                                quad->tex0.halves.attr = clut;
                            }
                        } else {
                            clut = texture->clut;
                            quad->tex0.halves.attr = clut;
                        }
                        quad->tex0.halves.uv = scratch->uv_v_start + scratch->uv_u_start;
                        quad->tex1.halves.uv = scratch->uv_v_start + scratch->uv_u_extent;
                        blend_override = sprite->tpage_abr;
                        if (blend_override != 0) {
                            tpage = blend_override + (texture->tpage & ~BLEND_MASK);
                        } else {
                            tpage = texture->tpage;
                        }
                        quad->tex1.halves.attr = tpage;
                        quad->tex2.halves.uv = scratch->uv_v_extent + scratch->uv_u_start;
                        quad->tex3.halves.uv = scratch->uv_v_extent + scratch->uv_u_extent;
                        if (quad->xy0.parts.x > quad->xy3.parts.x) {
                            quad->tex1.bytes.u--;
                            quad->tex3.bytes.u--;
                        }
                        if (quad->xy0.parts.y > quad->xy3.parts.y) {
                            quad->tex2.bytes.v--;
                            quad->tex3.bytes.v--;
                        }

                        primitive_code = texture->code;
                        sprite->color.c.cd = primitive_code;
                        render_flags = scratch->render_flags;
                        if (render_flags & SPRITE_SET_SEMI_TRANS) {
                            if (render_flags & SPRITE_SEMI_TRANS) {
                                sprite_code = primitive_code | GPU_CODE_SEMI_TRANS;
                                sprite->color.c.cd = sprite_code;
                            } else {
                                sprite_code = primitive_code & ~GPU_CODE_SEMI_TRANS;
                                sprite->color.c.cd = sprite_code;
                            }
                        }

                        quad->color.word = sprite->color.word;
                        addPrim(&scratch->ordering_table[scratch->ot_index], quad);
                    }
                }
            }
        }
        if ((s8)texture->flags < 0) { /* SPRITE_PART_LAST */
            break;
        }
        texture++;
    }
    PopMatrix();
}

/* Draws this sphere mesh, then every mesh chained to its node by chain_next, each with its own node's position and
 * sprite. */
s32 draw_chained_sphere_meshes(TexturedSparkSphereBody *mesh, ObjectPosition *position, SpriteFrameState *sprite) {
    ObjectNodeHeader *node;

    for (;;) {
        draw_textured_sphere_mesh(mesh, position, sprite, 0);
        node = NODE_HEADER(mesh)->chain_next;
        if (node == NULL) {
            return 0;
        }
        mesh = NODE_BODY(node);
        position = node->position;
        sprite = node->sprite;
    }
}

/* Draws a chain of points as translucent additive dots, their color scaled by the intensity. */
s32 project_colored_point(TerrainSeekingPointBody *render_data, ObjectPosition *position,
                          SpriteFrameState *unused_sprite) {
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
            point_packet->color.c.cd = GPU_TILE_1 | GPU_CODE_SEMI_TRANS;
            point_packet->color.c.b = blue;

            addPrim(&scratch->ordering_table[scratch->sort_depth], point_packet);

            mode_packet = scratch->packet_cursor;
            scratch->packet_cursor = mode_packet + 1;
            SetDrawMode(mode_packet, 0, GPU_DITHER_OFF, GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0) & 0xFFFF, NULL);

            addPrim(&scratch->ordering_table[scratch->sort_depth], mode_packet);
        }

        next_node = NODE_HEADER(render_data)->chain_next;
        render_data = NODE_BODY(next_node);
        if (next_node == NULL) {
            break;
        }
        position = next_node->position;
    } while (1);
    (*context_slot)->packetCursor = scratch->packet_cursor;
    return 0;
}

/* Moves a fading point by its Z velocity while it is above the ground, and removes it once faded out. */
void update_point_effect_toward_terrain(TerrainSeekingPointBody *body, ObjectPosition *position) {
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
    s32 direction,
    s32 color,
    s16 intensity,
    s16 x_offset,
    s16 y_offset,
    s16 z_offset) {
    TerrainSeekingPointBody *body;
    ObjectNodeHeader *effect_obj;
    u16 jitter;
    u16 effect_pos;

    effect_obj = alloc_list_node(NODE_WITH_PLAIN_SPRITE | NODE_EVICTABLE, &source_obj->next);
    if (effect_obj != NULL) {
        effect_obj->update_callback = update_point_effect_toward_terrain;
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
        body->direction = direction;
        body->intensity = intensity;
        body->divisor = intensity;
        register_node(effect_obj, project_colored_point);
        body->z_velocity = rand() + 0x10000;
        body->color = color;
    }
}

/* TargetParticleStatusSpellBody.burst_started signals the spark burst to the spell. */
enum WaterProtectBurst {
    DEWALL_BURST_PENDING = 0, /* Keep the spell waiting until its child starts the burst */
    DEWALL_BURST_STARTED = 1, /* Release the waiting spell as the spark child starts emitting particles */
};

/* Runs a textured spark sphere: it widens, shrinks, throws out 32 sparks, then fades and is removed. */
void update_dewall_sphere_effect(TexturedSparkSphereBody *sphere, ObjectPosition *unused_position,
                                 SpriteFrameState *sprite) {
    s16 previous_u;
    s16 opening_radius;
    s16 closing_radius;
    s32 i;
    s32 color;
    s32 intensity;
    s32 x_offset;
    s32 y_offset;
    s32 z_offset;
    s32 velocity;

    sphere_particle_effect_updated = 1;

    switch (sphere->mode) {
    case SPARK_SPHERE_UNFURL:
        opening_radius = sphere->current_radius;
        sphere->radius.w.frac = 0;
        sphere->radius.w.i = opening_radius;
        previous_u = sphere->sprite_source.rect.u0;
        sphere->sprite_source.rect.u0 += 2;
        if ((u8)(previous_u + 2) >= 224) {
            sphere->sprite_source.rect.u0 = previous_u - 30;
        }
        sphere->latitude_span += 0x28;
        if (sphere->latitude_span < ANGLE_HALF_TURN) {
            return;
        }
        sphere->latitude_span = ANGLE_HALF_TURN;
        sphere->mode++;
        return;

    case SPARK_SPHERE_HOLD_OPEN:
        previous_u = sphere->sprite_source.rect.u0;
        sphere->sprite_source.rect.u0 += 2;
        if ((u8)(previous_u + 2) >= 224) {
            sphere->sprite_source.rect.u0 = previous_u - 30;
        }
        sphere->timer++;
        if (sphere->timer >= 11) {
            sphere->timer = 0;
            sphere->mode++;
        }
        closing_radius = sphere->current_radius;
        sphere->radius.w.frac = 0;
        sphere->velocity = 0;
        sphere->acceleration = -0x900;
        sphere->radius.w.i = closing_radius;
        return;

    case SPARK_SPHERE_CONTRACT:
        previous_u = sphere->sprite_source.rect.u0;
        sphere->sprite_source.rect.u0 += 2;
        if ((u8)(previous_u + 2) >= 224) {
            sphere->sprite_source.rect.u0 = previous_u - 30;
        }
        if (sphere->radius.w.i < 31) {
            sphere->timer = 0;
            sphere->mode++;
            return;
        }
        velocity = sphere->velocity + sphere->acceleration;
        sphere->radius.v += velocity;
        sphere->velocity = velocity;
        sphere->current_radius = sphere->radius.w.i;
        return;

    case SPARK_SPHERE_HOLD_SMALL:
        previous_u = sphere->sprite_source.rect.u0;
        sphere->sprite_source.rect.u0 += 2;
        if ((u8)(previous_u + 2) >= 224) {
            sphere->sprite_source.rect.u0 = previous_u - 30;
        }
        sphere->timer++;
        if (sphere->timer >= 31) {
            sphere->timer = 0;
            sphere->mode++;
            return;
        }
        return;

    case SPARK_SPHERE_BURST:
        sphere->sprite_source = spark_burst_sprite_source;
        sprite->source = &sphere->sprite_source;
        sphere->timer = 0;
        sphere->mode++;
        sphere->spell->burst_started = DEWALL_BURST_STARTED;

        for (i = 0; i < 0x20; i++) {
            intensity = (rand() & 0xFF) | 0x80;
            x_offset = (s16)((rand() & 0x7F) - 0x40);
            y_offset = (s16)((rand() & 0x7F) - 0x40);
            z_offset = (rand() & 0x3F) - 0x60;
            color = 0xE04040;
            create_terrain_seeking_point_effect(NODE_HEADER(sphere), 0, color, intensity, x_offset, y_offset, z_offset);
        }
        return;

    case SPARK_SPHERE_HOLD_BURST:
        sphere->timer++;
        if (sphere->timer >= 16) {
            sphere->timer = 0;
            sphere->mode++;
            return;
        }
        return;

    case SPARK_SPHERE_FADE:
        if (sprite->color.c.r >= 5) {
            sprite->color.c.r -= 5;
            sprite->color.c.g -= 5;
            sprite->color.c.b -= 5;
        }
        if (sprite->color.c.r < 6) {
            sphere->timer = 0;
            sphere->mode++;
            return;
        }
        return;

    case SPARK_SPHERE_REMOVE:
        sphere->timer--;
        if (sphere->timer > 0) {
            return;
        }
        NODE_MARK_REMOVE(sphere);
        return;
    default:
        return;
    }
}

/* spell.phase of the water-protection spell, which guards its target against fire. */
enum WaterProtectSpellPhase {
    WATER_PROTECT_BEGIN = 0, /* set colour, size and direction */
    WATER_PROTECT_AT_CASTER = 1, /* stay at the caster until it lets the spell go, then aim */
    WATER_PROTECT_FLY = 2, /* fly to the target; at a wall or without a target go to the end */
    WATER_PROTECT_ARRIVE = 3, /* create the sphere at the target */
    WATER_PROTECT_SPLASH = 4, /* fade and throw particles for 29 ticks, then hide the sprite */
    WATER_PROTECT_WAIT_BURST = 5, /* wait until the sphere throws out its sparks */
    WATER_PROTECT_TINT_TARGET = 6, /* tint the target and back, then set the status */
    WATER_PROTECT_FINISH = 7, /* wait until no particle was updated, then remove */
};

/* Update the effect quad, copy its position and color, and flag completion based on owner state. */
void update_effect_quad_and_completion(RotatingEffectQuadBody *effect, ObjectPosition *position,
                                       SpriteFrameState *sprite) {
    s32 y_factor;
    s16 next_angle;
    u16 angle;
    TargetParticleStatusSpellBody *owner;

    owner = effect->owner;
    sphere_particle_effect_updated = 1;
    if (owner->quad_marker == 0x37) {
        effect->vertex_x[0] = (effect->radius * rcos(effect->angle)) >> 12;
        y_factor = rsin(effect->angle);
        effect->vertex_y[0] = (effect->radius * y_factor) >> 12;
        effect->vertex_z[0] = 0;
        effect->vertex_x[1] = effect->vertex_x[0] + 16;
        effect->vertex_x[2] = effect->vertex_x[0];
        effect->vertex_x[3] = effect->vertex_x[0] + 16;
        effect->vertex_y[1] = effect->vertex_y[0];
        effect->vertex_y[2] = effect->vertex_y[0];
        effect->vertex_y[3] = effect->vertex_y[0];
        effect->vertex_z[1] = effect->vertex_z[0];
        effect->vertex_z[2] = effect->vertex_z[0] + 16;
        effect->vertex_z[3] = effect->vertex_z[0] + 16;
        position->x.v = effect->source_position->x.v;
        position->y.v = effect->source_position->y.v;
        position->z.v = effect->source_position->z.v;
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

const EffectDirectionOffsets textured_quad_octant_offsets = { { { 8, 0 }, { 8, 8 }, { 0, 8 }, { -8, 8 }, { -8, 0 }, { -8, -8 }, { 0, -8 }, { 8, -8 } } };

static __inline__ void advance_dewall_flicker(TargetParticleStatusSpellBody *effect) {
    if (effect->flicker_phase == 0) {
        effect->flicker_phase = 1;
        effect->sprite_part.rect.u0 += 24;
    } else {
        effect->sprite_part.rect.u0 -= 24;
        effect->flicker_phase = 0;
    }
}

/* Moves an effect toward its target, emits particles, changes target colors, and applies a timed status. */
void update_dewall_spell(TargetParticleStatusSpellBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    SVECTOR delta;
    EffectDirectionOffsets direction_steps;
    ActorRecord *caster;
    ObjectNodeHeader *caster_node;
    ObjectPosition *caster_position;
    ObjectPosition *target_position;
    void *quad_or_sphere;
    ActorRecord *target;
    SpriteFrameState *child_sprite;
    ObjectPosition *child_position;
    u32 spell_phase;
    s16 old_phase_timer;
    s16 travel_left;
    s32 over_gap;
    s32 trig_value;
    s32 random_bits;
    s32 i;
    s32 neutral_color;
    s32 unit_scale;
    u16 caster_z;
    ObjectNodeHeader *second_spawn;
    TexturedSparkSphereBody *sphere;
    ActorRecord *target_actor;
    s32 parts_updated;

    caster = effect->spell.caster;
    direction_steps = textured_quad_octant_offsets;
    spell_phase = effect->spell.phase;
    caster_node = NODE_HEADER(caster);
    caster_position = caster_node->position;
    switch (spell_phase) {
    case WATER_PROTECT_BEGIN:
        neutral_color = COLOR_NEUTRAL;
        sprite->color.word = neutral_color;
        unit_scale = ONE;
        sprite->scale_x = sprite->scale_y = unit_scale;
        effect->sprite_part = animated_effect_sprite_source;
        sprite->source = &effect->sprite_part;
        sphere_particle_effect_updated = 1;
        effect->direction = FACING_DIRECTION(caster->creature.facing);
        effect->spell.phase++;
    /* fallthrough */
    case WATER_PROTECT_AT_CASTER:
        if (get_sprite_attachment_vector(caster_node->sprite->source,
                                         caster_node->sprite, &delta, 0) == NULL) {
            if (!(caster_node->sprite->flags & SPRITE_OFFSCREEN)) {
                return;
            }
        }
        position->x.w.i = caster_position->x.w.i;
        position->y.w.i = caster_position->y.w.i;
        caster_z = caster_position->z.w.i;
        position->z.w.i = caster_z;
        if (!(caster_node->sprite->flags & SPRITE_OFFSCREEN)) {
            position->x.w.i += delta.vx;
            position->y.w.i += delta.vy;
            position->z.w.i += delta.vz;
        } else {
L0_adjust_z:
                                       /* This separate branch for z is written this way to match the original. */
            position->z.w.i = caster_z - 64;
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
        if (caster->creature.target != NULL) {
            SpriteFrameState *caster_sprite;
            target_position = NODE_HEADER(caster->creature.target)->position;
            effect->dest_x = target_position->x.w.i;
            effect->dest_y = target_position->y.w.i;
            effect->dest_z =
                target_position->z.w.i - entity_height_offsets[caster->creature.target->creature.species] - 96;
            caster_sprite = NODE_HEADER(caster)->sprite;
            effect->front_tile_x = caster_sprite->tile_x +
                                   dir_step_x[effect->direction];
            effect->front_tile_y = caster_sprite->tile_y +
                                   dir_step_y[effect->direction];
            target_position = NODE_HEADER(caster->creature.target)->position;
            if (caster->creature.target_tile_x != caster_sprite->tile_x) {
                effect->travel_ticks = abs(position->x.w.i - target_position->x.w.i) /
                                       abs(direction_steps.entries[effect->direction].x);
            } else {
                effect->travel_ticks = abs(position->y.w.i - target_position->y.w.i) /
                                       abs(direction_steps.entries[effect->direction].y);
            }
        } else {
            effect->travel_ticks = 128;
            effect->dest_x = position->x.w.i +
                             direction_steps.entries[effect->direction].x * effect->travel_ticks;
            effect->dest_y = position->y.w.i +
                             direction_steps.entries[effect->direction].y * effect->travel_ticks;
            effect->dest_z = caster->creature.ground_height - 80;
        }
        position->velocity_x.v = direction_steps.entries[effect->direction].x << 16;
        position->velocity_y.v = direction_steps.entries[effect->direction].y << 16;
        position->velocity_z.v =
            ((effect->dest_z << 16) - position->z.v) /
            effect->travel_ticks;
        effect->phase_timer = 0;
        effect->quad_marker = 55;
        effect->spell.phase++;
        for (i = 0; i < 8; i++) {
            ObjectNodeHeader *spawn;
            spawn = alloc_flagged_object_node(NODE_WITH_SPRITE);
            if (spawn != NULL) {
                s32 scale;
                s32 brightness;
                RotatingEffectQuadBody *quad;

                quad_or_sphere = NODE_BODY(spawn);
                quad = quad_or_sphere;
                quad->source_actor = caster;
                quad->source_position = position;
                quad->source_sprite = sprite;
                quad->owner = effect;
                spawn->update_callback = update_effect_quad_and_completion;
                register_node(spawn, project_linked_quad_record);
                child_sprite = spawn->sprite;
                child_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                child_sprite->tpage_abr = BLEND_ADD;
                child_position = spawn->position;
                quad->radius = (rand() & 7) + 12;
                quad->angle = rand() & ANGLE_MASK;
                child_sprite->angle_x = (rand() & 0xFF) << 4;
                child_sprite->angle_y = (rand() & 0xFF) << 4;
                child_sprite->angle_z = (rand() & 0xFF) << 4;
                trig_value = rcos(quad->angle);
                child_position->x.v = (quad->radius * trig_value) << 4;
                trig_value = rsin(quad->angle);
                child_position->y.v = (quad->radius * trig_value) << 4;
                child_position->z.w.i = position->z.w.i;
                child_sprite = spawn->sprite;
                scale = ONE;
                child_sprite->scale_x = child_sprite->scale_y = scale;
                brightness = COLOR_NEUTRAL_LEVEL;
                child_sprite->color.c.r = child_sprite->color.c.g = child_sprite->color.c.b = brightness;
                quad->sprite_source = animated_effect_burst_sprite_source;
                child_sprite->source = &quad->sprite_source;
            }
        }
        return;

    case WATER_PROTECT_FLY:
        advance_dewall_flicker(effect);
        over_gap = is_over_floor_gap_without_target(position->x.w.i, position->y.w.i,
                                                    position->z.w.i, caster->creature.target);
        if (over_gap == 0) {
            target = caster->creature.target;
            if (target == NULL) {
                sprite->color.c.r -= 4;
                sprite->color.c.g -= 4;
                sprite->color.c.b -= 4;
                if (sprite->color.c.r == 0) {
                    effect->travel_ticks = 1;
                }
            }
            travel_left = --effect->travel_ticks;
            if (travel_left > 0) {
                goto L1_calc;
            }
            if (caster->creature.target != NULL) {
                effect->spell.phase = WATER_PROTECT_ARRIVE;
                effect->phase_timer = 0;
                target_position = NODE_HEADER(caster->creature.target)->position;
                position->x.w.i = target_position->x.w.i;
                position->y.w.i = target_position->y.w.i;
                position->z.w.i = effect->dest_z;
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
        position->velocity_x.v =
            ((effect->dest_x << 16) - position->x.v) / travel_left;
        position->velocity_y.v =
            ((effect->dest_y << 16) - position->y.v) /
            effect->travel_ticks;
        position->velocity_z.v =
            ((effect->dest_z << 16) - position->z.v) /
            effect->travel_ticks;
        position->x.v += position->velocity_x.v;
        position->y.v += position->velocity_y.v;
        position->z.v += position->velocity_z.v;
        return;

    case WATER_PROTECT_ARRIVE:
        advance_dewall_flicker(effect);
        second_spawn = alloc_flagged_object_node(NODE_WITH_SPRITE);
        if (second_spawn != NULL) {
            quad_or_sphere = NODE_BODY(second_spawn);
            sphere = quad_or_sphere;
            sphere->timer = 0;
            sphere->owner = caster;
            sphere->target = caster->creature.target;
            sphere->spell = effect;
            sphere->columns = 0x0C;
            sphere->rows = 8;
            sphere->latitude_span = 0;
            sphere->longitude_offset = 0;
            sphere->unk_12 = 0;
            sphere->unk_1C = 0;
            sphere->current_radius = 64;
            target_position = NODE_HEADER(caster->creature.target)->position;
            second_spawn->update_callback = update_dewall_sphere_effect;
            register_node(second_spawn, draw_chained_sphere_meshes);
            child_sprite = second_spawn->sprite;
            child_sprite->tpage_abr = BLEND_ADD;
            child_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            child_position = second_spawn->position;
            child_position->x.v = target_position->x.v;
            child_position->y.v = target_position->y.v;
            target_actor = caster->creature.target;
            child_position->z.v = target_position->z.v -
                                  (entity_height_offsets[target_actor->creature.species] << 15);
            child_sprite = second_spawn->sprite;
            child_sprite->scale_x = child_sprite->scale_y = ONE;
            child_sprite->color.c.r = child_sprite->color.c.g = child_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            sphere->sprite_source = animated_effect_target_sprite_source;
            child_sprite->source = &sphere->sprite_source;
        }
        effect->spell.phase = WATER_PROTECT_SPLASH;
        effect->phase_timer = 0;
        return;

    case WATER_PROTECT_SPLASH:
        effect->phase_timer++;
        if (effect->phase_timer < 30) {
            sprite->color.c.r = ((30 - effect->phase_timer) * COLOR_NEUTRAL_LEVEL) / 30;
            sprite->color.c.g = ((30 - effect->phase_timer) * COLOR_NEUTRAL_LEVEL) / 30;
            sprite->color.c.b = ((30 - effect->phase_timer) * 0xE0) / 30;
            advance_dewall_flicker(effect);
            for (i = 0; i < 4; i++) {
                random_bits = rand();
                create_terrain_seeking_point_effect(NODE_HEADER(effect), effect->direction, 0x00E02020,
                                                    (random_bits & 0xFF) | 0x80, 0, 0, 0);
            }
            return;
        }
        effect->spell.phase++;
        effect->phase_timer = 0;
        sprite->flags |= SPRITE_HIDDEN;
        return;

    case WATER_PROTECT_WAIT_BURST:
        if (effect->burst_started == DEWALL_BURST_PENDING) {
            return;
        }
        effect->phase_timer = 0;
        effect->spell.phase++;
        return;

    case WATER_PROTECT_TINT_TARGET: {
        ActorRecord *tinted_target;
        ActorRecord *fade_actor;
        SpriteFrameState *target_sprite;
        effect->phase_timer++;
        fade_actor = caster->creature.target;
        fade_actor->creature.state_flags |= ACTOR_NO_STATUS_TINT;
        target_sprite = NODE_HEADER(fade_actor)->sprite;
        if (effect->phase_timer >= 36) {
            target_sprite->color.c.r += 2;
            target_sprite->color.c.g += 2;
            target_sprite->color.c.b -= 3;
        } else {
            target_sprite->color.c.r -= 2;
            target_sprite->color.c.g -= 2;
            target_sprite->color.c.b += 3;
        }
        if (effect->phase_timer < 71) {
            return;
        }
        tinted_target = caster->creature.target;
        tinted_target->creature.state_flags &= ~ACTOR_NO_STATUS_TINT;
        target_sprite = NODE_HEADER(tinted_target)->sprite;
        target_sprite->color.c.r = target_sprite->color.c.g = target_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        apply_water_protect_status(caster->creature.target, effect->spell.variant, caster);
        effect->phase_timer = 13;
        effect->spell.phase++;
        return;
    }

    case WATER_PROTECT_FINISH:
        old_phase_timer = effect->phase_timer++;
        if (old_phase_timer < 15) {
            return;
        }
        parts_updated = sphere_particle_effect_updated;
        effect->phase_timer = old_phase_timer;
        if (parts_updated == 0) {
            g_dungeon_status.active_actor = NULL;
            NODE_MARK_REMOVE(effect);
            return;
        }
        sphere_particle_effect_updated = 0;
        return;
    }
}
