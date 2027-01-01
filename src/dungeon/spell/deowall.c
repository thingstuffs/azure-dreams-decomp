#include "dungeon/spell/deowall.h"
#include "engine/graphics/sprite_packet.h"
#include "dungeon/data.h"
#include "shared/dungeon_effect_views.h"
#include "shared/audio_commands.h"
#include "dungeon/effect/shaded_quad_scratch.h"
#include "shared/slus_callbacks.h"
#include "sdk/libc.h"
#include "sdk/libgpu.h"
#include "dungeon/effect/mesh.h"
#include "dungeon/effect/mesh/projectile_trail_flash.h"
#include "dungeon/effect/mesh/star_edge_effect.h"
#include "shared/actor_property_flags.h"
#include "shared/object_flags.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
#include "dungeon/effect/sprite/unaligned_direction_steps.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor/status.h"
#include "engine/graphics.h"
#include "dungeon/item/message.h"
#include "sdk/libgpu_packets.h"
#include "engine/graphics/line_packet.h"
#include "dungeon/system.h"
#include "dungeon/effect/screen.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "shared/game_work.h"
#include "sdk/libgte.h"
#include "shared/object_node.h"
#include "shared/position_views.h"
#include "shared/gpu_packets.h"
#include "sdk/libgpu_types.h"
#include "engine/graphics/sprite_scratch.h"
#include "shared/dungeon_moving_views.h"
#include "shared/dungeon_projectile_views.h"
#include "shared/entity_height_offsets.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"

enum {
    STAR_EDGE_EXTEND = 0,
    STAR_EDGE_REACH_END = 1,
    STAR_EDGE_FIRST_ROW_SECOND = 2,
    STAR_EDGE_CONTINUE_SLIDE = 3,
    STAR_EDGE_WRAP_ROW = 4,
    STAR_EDGE_NEXT_ROW_START = 5,
    STAR_EDGE_LAST_U_STEP = 6,
    STAR_EDGE_SWITCH_TO_LINE = 7,
    STAR_EDGE_IDLE = 8
};
#define STAR_VERTEX_COUNT 5
#define RADIAL_CLOUD_POINT_COUNT 0x17
#define STAR_EDGE_COUNT 5

enum DeowallTextureFrame {
    DEOWALL_FRAME_BASE_U = 0,
    DEOWALL_FRAME_U_PLUS_24 = 1
};

/* The Deowall spell: its meshes, points, projectile trail and star, and the wind protection it gives the target. */

void (*const deowall_entry)(ProjectileEffect *, ObjectPosition *, SpriteFrameState *) = update_deowall_spell;

/* Gives the target wind protection for some turns unless the target's mirror catches the spell. Party members get a
 * message. */
void apply_wind_protection_unless_reflected(ActorRecord *target, s32 variant, ActorRecord *caster) {
    void *message;
    void *message_start;

    if (try_reflect_spell_with_mirror(target, ACTOR_ELEMENT_WIND, caster) == 0) {
        /*
         * BUG: set_or_clear_actor_status_slot returns a slot index (0..3), or -1 on
         * failure. Testing it as nonzero prints the no-effect message for slot 0 and the success
         * message for a rejected insertion.
         * try_apply_confusion_status uses the nonnegative success test.
         */
        if ((set_or_clear_actor_status_slot(target, STATUS_WIND_PROTECT, get_random_scaled_value(variant & 0xFF) + 2)
             << 16) != 0) {
            if (target->creature.property_flags & ACTOR_PARTY_MEMBER) {
                display_message_after_actor_name(target, wind_protect_text);
                return;
            }
        } else if (target->creature.property_flags & ACTOR_PARTY_MEMBER) {
            message = get_unused_text_buffer();
            message_start = message;
            message = expand_text_control_codes(no_effect_target_prefix, message);
            message = append_entity_display_text(target, message);
            message = expand_text_control_codes(no_effect_target_period, message);
            clear_byte_and_advance(message);
            display_text_with_fullwidth_adjustment(message_start);
        }
    }
}

/* Transform the mesh and enqueue textured quads or lines in the ordering table. */
void transform_and_queue_mesh_primitives(StarEdgeEffectBody *mesh, ObjectPosition *mesh_pos, SpriteFrameState *sprite,
                                         s32 depth_bias) {
    ShadedQuadScratch *scratch = SHADED_QUAD_SCRATCH;
    SpritePartTexture *texture;
    s32 depth_offset;
    MATRIX matrix;
    u32 render_flags;
    u32 line_color;
    GameWork *game_work;

    game_work = &g_game_work;
    scratch->ordering_table = &game_work->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->local_matrix.t[0] = mesh_pos->x.w.i;
    scratch->local_matrix.t[1] = mesh_pos->y.w.i;
    scratch->local_matrix.t[2] = mesh_pos->z.w.i;
    sprite->flags |= SPRITE_OFFSCREEN;

    PushMatrix();

    scratch->scale.vx = scratch->scale.vy = scratch->scale.vz = ONE * 2;
    scratch->angles.vx = sprite->angle_x;
    scratch->angles.vz = sprite->angle_z;
    scratch->angles.vy = sprite->angle_y;
    RotMatrix(&scratch->angles, &scratch->local_matrix);
    ReadRotMatrix(&matrix);
    CompMatrix(&matrix, &scratch->local_matrix, &scratch->composed_matrix);
    ScaleMatrix(&scratch->composed_matrix, &scratch->scale);
    SetTransMatrix(&scratch->composed_matrix);
    SetRotMatrix(&scratch->composed_matrix);

    depth_offset = (s16)depth_bias;
    texture = sprite->source;
    scratch->render_flags = sprite->flags;

    for (;;) {
        if (mesh->texture.rect.width != 0) {
            SpriteQuadPacket *packet;
            s32 ot_index;
            u8 primitive_code;
            s32 blend_override;
            GpuContext *render_state;

            render_state = game_work->draw_buffer;
            packet = render_state->packetCursor;
            render_state->packetCursor = packet + 1;

            scratch->uv_u_start = texture->rect.u0;
            scratch->uv_v_start = texture->rect.v0;
            scratch->uv_u_extent = texture->rect.width;
            scratch->uv_v_extent = texture->rect.height;

            scratch->vertices[0].vx = mesh->quad_x[0];
            scratch->vertices[1].vx = mesh->quad_x[1];
            scratch->vertices[2].vx = mesh->quad_x[2];
            scratch->vertices[3].vx = mesh->quad_x[3];
            scratch->vertices[0].vy = mesh->quad_y[0];
            scratch->vertices[1].vy = mesh->quad_y[1];
            scratch->vertices[2].vy = mesh->quad_y[2];
            scratch->vertices[3].vy = mesh->quad_y[3];
            scratch->vertices[0].vz = mesh->quad_z[0];
            scratch->vertices[1].vz = mesh->quad_z[1];
            scratch->vertices[2].vz = mesh->quad_z[2];
            scratch->vertices[3].vz = mesh->quad_z[3];

            ot_index = RotAverage4(&scratch->vertices[0], &scratch->vertices[1], &scratch->vertices[2],
                                   &scratch->vertices[3], &packet->xy0.word, &packet->xy1.word, &packet->xy2.word,
                                   &packet->xy3.word, &scratch->depth_cue, &scratch->gte_flag) -
                       depth_offset - 6;
            scratch->ot_index = ot_index;

            if ((u32)ot_index < GPU_ORDER_DEPTH_COUNT &&
                (SPRITE_ON_SCREEN(packet->xy0.parts.x, packet->xy0.parts.y) |
                 SPRITE_ON_SCREEN(packet->xy1.parts.x, packet->xy1.parts.y) |
                 SPRITE_ON_SCREEN(packet->xy2.parts.x, packet->xy2.parts.y) |
                 SPRITE_ON_SCREEN(packet->xy3.parts.x, packet->xy3.parts.y))) {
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

                if (sprite->clut != 0) {
                    if (scratch->render_flags & SPRITE_OWN_CLUT) {
                        packet->tex0.halves.attr = sprite->clut;
                    } else {
                        packet->tex0.halves.attr = sprite->clut + texture->clut;
                    }
                } else {
                    packet->tex0.halves.attr = texture->clut;
                }

                packet->tex0.halves.uv = scratch->uv_v_start +
                                         scratch->uv_u_start;
                packet->tex1.halves.uv = scratch->uv_v_start + scratch->uv_u_extent;

                blend_override = sprite->tpage_abr;
                if (blend_override != 0) {
                    packet->tex1.halves.attr = blend_override + (texture->tpage & ~BLEND_MASK);
                } else {
                    packet->tex1.halves.attr = texture->tpage;
                }

                packet->tex2.halves.uv = scratch->uv_v_extent + scratch->uv_u_start;
                packet->tex3.halves.uv = scratch->uv_v_extent + scratch->uv_u_extent;

                if (packet->xy0.parts.x > packet->xy3.parts.x) {
                    packet->tex1.bytes.u--;
                    packet->tex3.bytes.u--;
                }
                if (packet->xy0.parts.y > packet->xy3.parts.y) {
                    packet->tex2.bytes.v--;
                    packet->tex3.bytes.v--;
                }

                primitive_code = texture->code;
                sprite->color.c.cd = primitive_code;
                render_flags = scratch->render_flags;
                if (render_flags & SPRITE_SET_SEMI_TRANS) {
                    sprite->color.c.cd = (render_flags & SPRITE_SEMI_TRANS) ? (primitive_code | GPU_CODE_SEMI_TRANS)
                                                                            : (primitive_code & ~GPU_CODE_SEMI_TRANS);
                }

                packet->color.word = sprite->color.word;
                addPrim(&scratch->ordering_table[scratch->ot_index], packet);
            }
        }

        if (mesh->texture.rect.width == 0) {
            s32 ot_index;
            FlatLinePacket *line;
            DR_MODE *mode_packet;
            GpuContext *render_state;
            GpuContext *draw_context;

            render_state = game_work->draw_buffer;
            line = render_state->packetCursor;
            render_state->packetCursor = line + 1;

            scratch->vertices[0].vx = scratch->vertices[2].vx = (mesh->quad_x[0] + mesh->quad_x[2]) / 2;
            scratch->vertices[1].vx = scratch->vertices[3].vx = (mesh->quad_x[1] + mesh->quad_x[3]) / 2;
            scratch->vertices[0].vy = scratch->vertices[2].vy = (mesh->quad_y[0] + mesh->quad_y[2]) / 2;
            scratch->vertices[1].vy = scratch->vertices[3].vy = (mesh->quad_y[1] + mesh->quad_y[3]) / 2;
            scratch->vertices[0].vz = scratch->vertices[2].vz = (mesh->quad_z[0] + mesh->quad_z[2]) / 2;
            scratch->vertices[1].vz = scratch->vertices[3].vz = (mesh->quad_z[1] + mesh->quad_z[3]) / 2;

            ot_index = RotAverage4(&scratch->vertices[0], &scratch->vertices[1], &scratch->vertices[2],
                                   &scratch->vertices[3], &line->first_xy.word, &line->second_xy.word,
                                   &line->first_xy.word, &line->second_xy.word,
                                   &scratch->depth_cue, &scratch->gte_flag) -
                       depth_offset - 6;
            scratch->ot_index = ot_index;

            render_flags = scratch->render_flags;
            if (render_flags & SPRITE_SET_SEMI_TRANS) {
                if (render_flags & SPRITE_SEMI_TRANS) {
                    sprite->color.c.cd |= GPU_CODE_SEMI_TRANS;
                } else {
                    sprite->color.c.cd &= ~GPU_CODE_SEMI_TRANS;
                }
            }

            line_color = sprite->color.word;
            setlen(line, GPU_LINE_F2_LENGTH);
            line->color.word = line_color;
            line->color.c.cd = GPU_LINE_F2 | GPU_CODE_SEMI_TRANS;
            addPrim(&scratch->ordering_table[scratch->ot_index], line);

            draw_context = game_work->draw_buffer;
            mode_packet = draw_context->packetCursor;
            draw_context->packetCursor = mode_packet + 1;
            SetDrawMode(mode_packet, 0, GPU_DITHER_OFF, GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0), NULL);
            addPrim(&scratch->ordering_table[scratch->ot_index], mode_packet);
        }

        if (texture->flags < 0) {
            break;
        }
        texture++;
    }
    PopMatrix();
}

/* Draw each registered star edge with its own position and sprite. */
s32 draw_chained_mesh_records(StarEdgeEffectBody *mesh, ObjectPosition *position, SpriteFrameState *sprite) {
    ObjectNodeHeader *node;

    for (;;) {
        transform_and_queue_mesh_primitives(mesh, position, sprite, 0);
        node = NODE_HEADER(mesh)->chain_next;
        if (node == NULL) {
            return 0;
        }
        mesh = NODE_BODY(node);
        position = node->position;
        sprite = node->sprite;
    }
}

/* Projects points and adds brightness-scaled pixel primitives to the ordering table. */
s32 project_shaded_points_to_ordering_table(RandomRadialVectorEffectBody *points, ObjectPosition *position,
                                            SpriteFrameState *sprite) {
    MATRIX view_matrix;
    MATRIX *model_matrix;
    ShadedQuadScratch *scratch;
    MATRIX *transform_matrix;
    GameWork *global;
    void *buffer_or_cursor;
    GpuContext *cur_state;
    u8 *tag;
    GpuContext *frame;
    PointPacket *point_packet;
    DR_MODE *draw_mode_packet;
    s32 point_index;
    u32 depth;
    s32 point_count;
    s32 hard_zero = 0;
    u16 angle_y;
    u16 point_z;
    SVECTOR *vertex;
    s32 *depth_cue;
    s32 *projection_flags;
    u8 *point_tag;
    ObjectNodeHeader *next_node;

    global = &g_game_work;
    scratch = SHADED_QUAD_SCRATCH;
    model_matrix = &scratch->local_matrix;
    transform_matrix = &scratch->composed_matrix;
    do {
        scratch->local_matrix.t[0] = position->x.w.i;
        scratch->local_matrix.t[1] = position->y.w.i;
        scratch->local_matrix.t[2] = position->z.w.i;
        PushMatrix();
        scratch->scale.vx = scratch->scale.vy = scratch->scale.vz = ONE;
        scratch->angles.vx = sprite->angle_x;
        scratch->angles.vz = sprite->angle_z;
        angle_y = sprite->angle_y;
        scratch->angles.vy = angle_y;
        RotMatrix(&scratch->angles, model_matrix);
        ReadRotMatrix(&view_matrix);
        CompMatrix(&view_matrix, model_matrix, transform_matrix);
        ScaleMatrix(transform_matrix, &scratch->scale);
        SetTransMatrix(transform_matrix);
        SetRotMatrix(transform_matrix);
        buffer_or_cursor = global->draw_buffer;
        frame = buffer_or_cursor;
        buffer_or_cursor = frame->packetCursor;
        scratch->ordering_table = &frame->orderTag[GPU_ORDER_DEPTH_BASE];
        scratch->packet_cursor = buffer_or_cursor;
        point_index = 0;
        if (points->point_count > 0) {
            do {
                scratch->position.vx = points->point_x[point_index];
                scratch->position.vy = points->point_y[point_index];
                vertex = &scratch->position;
                point_z = points->point_z[point_index];
                cur_state = global->draw_buffer;
                depth_cue = &scratch->depth_cue;
                scratch->position.vz = point_z;
                point_packet = cur_state->packetCursor;
                projection_flags = &scratch->gte_flag;
                cur_state->packetCursor = point_packet + 1;
                depth = RotTransPers(vertex, &point_packet->xy,
                                     depth_cue, projection_flags);
                scratch->ot_index = depth;
                if (depth < GPU_ORDER_DEPTH_LIMIT) {
                    point_packet->color.word = points->color;
                    point_packet->color.c.r = ((point_packet->color.c.r * points->intensity) / points->divisor);
                    point_packet->color.c.g = ((point_packet->color.c.g * points->intensity) / points->divisor);
                    point_packet->color.c.b = ((point_packet->color.c.b * points->intensity) / points->divisor);
                    setlen(point_packet, GPU_TILE_1_LENGTH);
                    point_packet->color.c.cd = GPU_TILE_1 | GPU_CODE_SEMI_TRANS;
                    point_tag = (u8 *)(scratch->ot_index * 4);
                    point_tag += (u32)scratch->ordering_table;
                    addPrim(&scratch->ordering_table[scratch->ot_index], point_packet);
                    draw_mode_packet = global->draw_buffer->packetCursor;
                    global->draw_buffer->packetCursor = draw_mode_packet + 1;
                    SetDrawMode(draw_mode_packet, 0, GPU_DITHER_OFF,
                                GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0) & 0xFFFF, NULL);
                    tag = (u8 *)(scratch->ot_index * 4);
                    tag += (u32)scratch->ordering_table;
                    addPrim(&scratch->ordering_table[scratch->ot_index], draw_mode_packet);
                    point_count = points->point_count;
                } else {
                    point_count = points->point_count;
                }
                point_index += 1;
            } while (point_index < point_count);
        }
        PopMatrix();
        next_node = NODE_HEADER(points)->chain_next;
        points = NODE_BODY(next_node);
        if (next_node == NULL) {
            break;
        }
        position = next_node->position;
        sprite = next_node->sprite;
    } while (1);
    return hard_zero;
}

/* Spins the point cloud about Z and fades it, removing it once its intensity runs out. */
void rotate_point_cloud_until_expired(RandomRadialVectorEffectBody *body, ObjectPosition *unused_position,
                                      SpriteFrameState *sprite) {
    s16 remaining;

    sprite->angle_z += body->spin_rate;
    remaining = body->intensity - 0x20;
    wind_protection_part_updated[0] = 1;
    body->intensity = remaining;
    if (remaining <= 0) {
        NODE_MARK_REMOVE(body);
    }
}

/* Draws a chain of points as translucent additive dots, their color scaled by the intensity. */
s32 project_colored_point_to_ordering_table(TerrainSeekingColoredPointBody *render_data, ObjectPosition *position,
                                            SpriteFrameState *unused_sprite) {
    GpuContext **context_slot;
    SpriteQuadScratch *scratch;
    GpuContext *context;
    PointPacket *point_packet;
    DR_MODE *mode_packet;
    ObjectNodeHeader *next_node;
    u8 blue;
    u32 depth_index;

    context_slot = &g_game_work.draw_buffer;
    context = *context_slot;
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
void update_colored_point_toward_terrain(TerrainSeekingColoredPointBody *point, ObjectPosition *position) {
    s16 minimum_height = position->z.w.i + 2;
    u16 query_x = position->x.w.i;
    u16 query_y = position->y.w.i;

    *wind_protection_part_updated = 1;
    if (position->z.w.i < sample_terrain_surface_height(query_x, query_y, minimum_height)) {
        position->z.v += point->z_velocity;
    }

    point->intensity -= 4;
    if (point->intensity <= 0) {
        NODE_MARK_REMOVE(point);
    }
}

/* Creates a colored point at a random offset around the source, with its direction, intensity and color and a random
 * vertical speed. */
void create_terrain_seeking_colored_point(
    ObjectNodeHeader *source,
    s32 direction,
    s32 color,
    s16 intensity,
    s16 x_offset,
    s16 y_offset,
    s32 z_offset_or_x_jitter) {
    s16 saved_direction = direction;
    u32 saved_color = color;
    s32 saved_z_offset = z_offset_or_x_jitter;
    ObjectNodeHeader *spawned_obj;
    TerrainSeekingColoredPointBody *point;
    s32 y_jitter;
    s32 z_jitter;
    s16 x_bias;
    s16 y_bias;
    s32 z_bias;
    s16 x_pos;
    s16 y_pos;
    s32 z_pos;
    ObjectPosition *x_dest;
    ObjectPosition *y_dest;
    ObjectPosition *z_dest;

    spawned_obj = alloc_list_node(NODE_WITH_PLAIN_SPRITE | NODE_EVICTABLE, &source->next);
    if (spawned_obj != NULL) {
        spawned_obj->update_callback = update_colored_point_toward_terrain;
        z_offset_or_x_jitter = rand() & 0x1F;
        x_pos = source->position->x.w.i;
        x_dest = spawned_obj->position;
        x_pos += z_offset_or_x_jitter;
        x_bias = x_offset - 16;
        x_pos += x_bias;
        x_dest->x.w.i = x_pos;

        y_jitter = rand() & 0x1F;
        y_pos = source->position->y.w.i;
        y_dest = spawned_obj->position;
        y_pos += y_jitter;
        y_bias = y_offset - 16;
        y_pos += y_bias;
        y_dest->y.w.i = y_pos;

        z_jitter = rand();
        z_jitter &= 0x1F;
        z_pos = (u16)source->position->z.w.i;
        point = NODE_BODY(spawned_obj);
        z_dest = spawned_obj->position;
        z_pos += z_jitter;
        z_bias = saved_z_offset - 16;
        z_pos += z_bias;
        z_dest->z.w.i = z_pos;
        point->direction = saved_direction;
        point->intensity = intensity;
        point->divisor = intensity;
        register_node(spawned_obj, project_colored_point_to_ordering_table);
        point->z_velocity = rand() + 0x10000;
        point->color = saved_color;
    }
}

/* Create an effect with 23 random radial vectors and initialize its position and state. */
void create_random_radial_vector_effect(s32 radius, s32 color, s16 intensity, s16 x, s16 y, s16 z) {
    /* The three signed coordinates are kept in unsigned copies because the original does it so. */
    u16 position_x = x;
    u16 position_y = y;
    u16 position_z = z;
    s32 point_index;
    s32 angle_a;
    s32 angle_b;
    s32 plane_radius;
    u32 component;
    ObjectPosition *position;
    ObjectNodeHeader *effect;
    RandomRadialVectorEffectBody *body;
    SpriteFrameState *sprite;

    effect = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != NULL) {
        body = NODE_BODY(effect);
        for (point_index = 0; point_index < RADIAL_CLOUD_POINT_COUNT; point_index++) {
            angle_a = rand() & ANGLE_MASK;
            angle_b = rand() & ANGLE_MASK;
            plane_radius = (radius * rcos(angle_a)) >> 12;
            component = (plane_radius * rsin(angle_b)) >> 12;
            body->point_x[point_index] = component;
            component = (plane_radius * rcos(angle_b)) >> 12;
            body->point_y[point_index] = component;
            component = (radius * rsin(angle_a)) >> 12;
            body->point_z[point_index] = component;
        }
        position = effect->position;
        position->x.w.i = position_x;
        position->y.w.i = position_y;
        position->z.w.i = position_z;
        sprite = effect->sprite;
        sprite->scale_x = sprite->scale_y = ONE;
        body->point_count = RADIAL_CLOUD_POINT_COUNT;
        effect->update_callback = rotate_point_cloud_until_expired;
        body->spin_rate = (rand() & 0x3F) + 0x3C;
        body->intensity = intensity;
        body->divisor = intensity;
        register_node(effect, project_shaded_points_to_ordering_table);
        body->color = color;
    }
}

/* Advance the effect animation, fade its colors, and mark it for removal when its lifetime ends. */
void update_fading_effect_animation(StarEdgeEffectBody *effect_data, ObjectPosition *unused_position,
                                    SpriteFrameState *sprite) {
    s32 tick_limit;
    s32 phase_state;

    wind_protection_part_updated[0] = 1;
    effect_data->remaining_ticks--;

    if (effect_data->phase_and_ticks.word == 0) {
        s32 mid_y;
        u16 mid_x;

        effect_data->tip_x =
            (effect_data->end_x + effect_data->quad_x[0]) / 2;
        mid_y = (effect_data->end_y + effect_data->quad_y[0]) / 2;
        effect_data->tip_y = mid_y;
        mid_x = effect_data->tip_x;
        effect_data->quad_y[1] = effect_data->quad_y[3] = mid_y;
        effect_data->quad_x[1] = effect_data->quad_x[3] = mid_x;
    }

    phase_state = effect_data->phase_and_ticks.word;
    tick_limit = 1;
    if (phase_state == tick_limit) {
        effect_data->tip_x =
            (effect_data->end_x + effect_data->quad_x[0]) / 2;
        effect_data->tip_x =
            (effect_data->end_x + effect_data->tip_x) / 2;
        effect_data->tip_y =
            (effect_data->end_y + effect_data->quad_y[0]) / 2;
        effect_data->tip_y =
            (effect_data->end_y + effect_data->tip_y) / 2;
        effect_data->quad_x[1] = effect_data->quad_x[3] =
            effect_data->tip_x;
        effect_data->quad_y[1] = effect_data->quad_y[3] =
            effect_data->tip_y;
    }

    if (effect_data->phase_and_ticks.word == 0x10000) {
        u32 end_x = (u16)effect_data->end_x;
        u32 end_y = (u16)effect_data->end_y;

        effect_data->quad_x[1] = effect_data->quad_x[3] = end_x;
        effect_data->quad_y[1] = effect_data->quad_y[3] = end_y;
    }

    if (effect_data->phase_and_ticks.parts.ticks == tick_limit) {
        s32 phase;
        effect_data->phase_and_ticks.parts.ticks = 0;
        phase = effect_data->phase_and_ticks.parts.phase;
        switch (phase) {
        case STAR_EDGE_EXTEND:
            effect_data->phase_and_ticks.parts.phase = STAR_EDGE_REACH_END;
            break;

        case STAR_EDGE_REACH_END:
            effect_data->phase_and_ticks.parts.phase = STAR_EDGE_FIRST_ROW_SECOND;
            effect_data->texture.rect.u0 += 32;
            break;

        case STAR_EDGE_FIRST_ROW_SECOND:
            effect_data->phase_and_ticks.parts.phase = STAR_EDGE_CONTINUE_SLIDE;
            effect_data->texture.rect.u0 += 32;
            break;

        case STAR_EDGE_CONTINUE_SLIDE:
            effect_data->phase_and_ticks.parts.phase = STAR_EDGE_WRAP_ROW;
            effect_data->texture.rect.u0 += 32;
            break;

        case STAR_EDGE_WRAP_ROW:
            effect_data->phase_and_ticks.parts.phase = STAR_EDGE_NEXT_ROW_START;
            effect_data->texture.rect.u0 = 128;
            effect_data->texture.rect.v0 += 32;
            break;

        case STAR_EDGE_NEXT_ROW_START:
            effect_data->phase_and_ticks.parts.phase = STAR_EDGE_LAST_U_STEP;
            effect_data->texture.rect.u0 += 32;
            break;

        case STAR_EDGE_LAST_U_STEP:
            effect_data->phase_and_ticks.parts.phase = STAR_EDGE_SWITCH_TO_LINE;
            effect_data->texture.rect.u0 += 32;
            break;

        case STAR_EDGE_SWITCH_TO_LINE:
            effect_data->texture.rect.width = 0;
            effect_data->texture.rect.height = 0;
            sprite->color.c.r = sprite->color.c.g = COLOR_CHANNEL_MAX;
            sprite->color.c.b = 0;
            effect_data->base_red = effect_data->base_green = COLOR_CHANNEL_MAX;
            effect_data->base_blue = 0;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            break;
        case STAR_EDGE_IDLE:
        default:
            break;
        }
    } else {
        effect_data->phase_and_ticks.parts.ticks++;
    }

    if (effect_data->remaining_ticks < 30) {
        sprite->color.c.r =
            (effect_data->base_red * effect_data->remaining_ticks) / 30;
        sprite->color.c.g =
            (effect_data->base_green * effect_data->remaining_ticks) / 30;
        sprite->color.c.b =
            (effect_data->base_blue * effect_data->remaining_ticks) / 30;
    }

    if (effect_data->remaining_ticks <= 0) {
        (NODE_HEADER(effect_data)->flags) |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Flickers the trail flash, fades it over its life and removes it when it ends or is off screen. */
void update_projectile_trail_flash(ProjectileTrailFlashBody *effect, s32 unused, SpriteFrameState *sprite) {
    wind_protection_part_updated[0] = 1;
    effect->remaining_ticks--;

    switch (effect->flicker_phase) {
    case DEOWALL_FRAME_BASE_U:
        effect->flicker_phase = DEOWALL_FRAME_U_PLUS_24;
        effect->texture.rect.u0 += 24;
        break;
    case DEOWALL_FRAME_U_PLUS_24:
        effect->flicker_phase = DEOWALL_FRAME_BASE_U;
        effect->texture.rect.u0 -= 24;
        break;
    }

    sprite->color.c.r =
        effect->base_red * effect->remaining_ticks /
        effect->duration;
    sprite->color.c.g =
        effect->base_green * effect->remaining_ticks /
        effect->duration;
    sprite->color.c.b =
        effect->base_blue * effect->remaining_ticks /
        effect->duration;

    if (effect->remaining_ticks <= 0) {
        NODE_MARK_REMOVE(effect);
    }

    if (sprite->flags & SPRITE_OFFSCREEN) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Peak channel levels shared by the wind protection sprites and particles. */
enum WindProtectTint {
    DEOWALL_YELLOW_BLUE = 0x20, /* Keep blue low in the yellow edge, splash and particle colors */
    DEOWALL_YELLOW_RG = 0xE0, /* Red and green of DeoWall's yellow star and its particles */
};

/* StarSequenceBody.mode controls the construction of the Deowall star. */
enum StarSequenceMode {
    STAR_BUILD_VERTICES = 0, /* Compute five points from the radius and base angle and reset the edge counter */
    STAR_SPAWN_EDGES = 1, /* Start a new edge every four updates until all five have been attempted */
};

/* Initializes a five-point star and spawns its edge effects over successive updates. */
void update_deowall_star_edges(StarSequenceBody *star, ObjectPosition *source_position) {
    ObjectNodeHeader *node;
    StarEdgeEffectBody *edge_data;
    SpriteFrameState *sprite;
    ObjectPosition *dest_position;
    s32 vertex_index;
    s32 angle_offset;
    s16 blended_coord;
    s32 mode;
    u16 y2;
    u16 y4;
    u16 y1;
    u16 y3;
    u16 y0;

    mode = star->mode;
    wind_protection_part_updated[0] = 1;

    switch (mode) {
    default:
        return;
    case STAR_BUILD_VERTICES:
        for (vertex_index = 0; vertex_index < STAR_VERTEX_COUNT; vertex_index++) {
            angle_offset = (vertex_index << 12) / STAR_VERTEX_COUNT;
            star->x[vertex_index] = (star->radius * rcos(star->base_angle + angle_offset)) >> 12;
            star->y[vertex_index] = (star->radius * rsin(star->base_angle + angle_offset)) >> 12;
        }

        star->edge_index = 0;
        star->frame = 0;
        star->mode++;
                        /* fallthrough */
    case STAR_SPAWN_EDGES:
        if (star->frame == 0) {
            star->frame++;
            node = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
            if (node == NULL) {
                break;
            }

            edge_data = NODE_BODY(node);
            edge_data->remaining_ticks = 55 - (star->edge_index * 4);
            node->update_callback = update_fading_effect_animation;
            register_node(node, draw_chained_mesh_records);

            sprite = node->sprite;
            sprite->flags &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));

            dest_position = node->position;
            dest_position->x.w.i = source_position->x.w.i;
            dest_position->y.w.i = source_position->y.w.i;
            dest_position->z.w.i = source_position->z.w.i;

            switch (star->edge_index) {
            case 0:
                edge_data->quad_x[0] = edge_data->quad_x[2] =
                    star->x[0];
                edge_data->quad_x[1] = edge_data->quad_x[3] =
                    star->x[2];
                edge_data->quad_y[0] = edge_data->quad_y[2] =
                    star->y[0];
                y2 = star->y[2];

                edge_data->quad_z[0] = edge_data->quad_z[1] = 0;
                edge_data->quad_z[2] = edge_data->quad_z[3] = 24;
                edge_data->quad_y[1] = edge_data->quad_y[3] = y2;
                break;
            case 1:
                edge_data->quad_x[0] = edge_data->quad_x[2] =
                    star->x[2];
                edge_data->quad_x[1] = edge_data->quad_x[3] =
                    star->x[4];
                edge_data->quad_y[0] = edge_data->quad_y[2] =
                    star->y[2];
                y4 = star->y[4];

                edge_data->quad_z[0] = edge_data->quad_z[1] = 0;
                edge_data->quad_z[2] = edge_data->quad_z[3] = 24;
                edge_data->quad_y[1] = edge_data->quad_y[3] = y4;
                break;
            case 2:
                edge_data->quad_x[0] = edge_data->quad_x[2] =
                    star->x[4];
                edge_data->quad_x[1] = edge_data->quad_x[3] =
                    star->x[1];
                edge_data->quad_y[0] = edge_data->quad_y[2] =
                    star->y[4];
                y1 = star->y[1];

                edge_data->quad_z[0] = edge_data->quad_z[1] = 0;
                edge_data->quad_z[2] = edge_data->quad_z[3] = 24;
                edge_data->quad_y[1] = edge_data->quad_y[3] = y1;
                break;
            case 3:
                edge_data->quad_x[0] = edge_data->quad_x[2] =
                    star->x[1];
                edge_data->quad_x[1] = edge_data->quad_x[3] =
                    star->x[3];
                edge_data->quad_y[0] = edge_data->quad_y[2] =
                    star->y[1];
                y3 = star->y[3];

                edge_data->quad_z[0] = edge_data->quad_z[1] = 0;
                edge_data->quad_z[2] = edge_data->quad_z[3] = 24;
                edge_data->quad_y[1] = edge_data->quad_y[3] = y3;
                break;
            case 4:
                edge_data->quad_x[0] = edge_data->quad_x[2] =
                    star->x[3];
                edge_data->quad_x[1] = edge_data->quad_x[3] =
                    star->x[0];
                edge_data->quad_y[0] = edge_data->quad_y[2] =
                    star->y[3];
                y0 = star->y[0];

                edge_data->quad_z[0] = edge_data->quad_z[1] = 0;
                edge_data->quad_z[2] = edge_data->quad_z[3] = 24;
                edge_data->quad_y[1] = edge_data->quad_y[3] = y0;
                break;
            default:
                break;
            }

            edge_data->end_x = edge_data->quad_x[1];
            edge_data->end_y = edge_data->quad_y[1];

            blended_coord = (edge_data->end_x + edge_data->quad_x[0]) / 2;
            edge_data->tip_x = blended_coord;
            blended_coord = (blended_coord + edge_data->quad_x[0]) / 2;
            edge_data->tip_x = blended_coord;

            blended_coord = (edge_data->end_y + edge_data->quad_y[0]) / 2;
            edge_data->tip_y = blended_coord;
            blended_coord = (blended_coord + edge_data->quad_y[0]) / 2;
            edge_data->tip_y = blended_coord;

            edge_data->quad_x[1] = edge_data->quad_x[3] =
                edge_data->tip_x;
            edge_data->quad_y[1] = edge_data->quad_y[3] =
                edge_data->tip_y;

            sprite = node->sprite;
            sprite->color.c.r = sprite->color.c.g = DEOWALL_YELLOW_RG;
            sprite->color.c.b = DEOWALL_YELLOW_BLUE;
            edge_data->base_red = edge_data->base_green = DEOWALL_YELLOW_RG;
            edge_data->base_blue = DEOWALL_YELLOW_BLUE;
            sprite->scale_x = sprite->scale_y = ONE;

            edge_data->texture = mesh_edge_payload_template;
            sprite->source = &edge_data->texture;
            return;
        } else {
            star->frame++;
            if (star->frame >= 4) {
                star->frame = 0;
                star->edge_index++;
                if (star->edge_index >= STAR_EDGE_COUNT) {
                    NODE_MARK_REMOVE(star);
                }
            }
            break;
        }
    }
}

typedef struct {
    s16 x;
    u16 y;
} Point __attribute__((packed));

typedef struct {
    Point p[DIRECTION_COUNT];
} PointTable __attribute__((packed));

const PointTable projectile_direction_steps = { { { 32, 0 }, { 32, 32 }, { 0, 32 }, { -32, 32 }, { -32, 0 }, { -32, 65504 }, { 0, 65504 }, { 32, 65504 } } };

/* spell.phase of the spell that protects its target from wind. */
enum WindProtectSpellPhase {
    WIND_PROTECT_BEGIN = 0,
    WIND_PROTECT_AT_CASTER = 1, /* stay at the caster until it lets the spell go, then aim */
    WIND_PROTECT_FLY = 2, /* fly on, leaving flashes behind; at a wall or without a target go to the end */
    WIND_PROTECT_ARRIVE = 3, /* create the star at the target */
    WIND_PROTECT_SPLASH = 4, /* fade and throw points for 20 ticks */
    WIND_PROTECT_BRIGHTEN = 5, /* throw points that grow brighter for 40 ticks */
    WIND_PROTECT_TINT_TARGET = 6, /* tint the target and back in 70 ticks, then try the protection */
    WIND_PROTECT_FINISH = 7, /* wait until no part was updated, then remove */
};

/* Runs the wind protection spell: it flies from the caster to the target, flashes and tints it, then tries to protect
 * it. */
void update_deowall_spell(ProjectileEffect *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    u16 origin_offset[4];
    PointTable direction_steps;
    ActorRecord *owner;
    ObjectNodeHeader *owner_node;
    ObjectNodeHeader *flash_node;
    ObjectNodeHeader *star_node;
    u16 facing;
    ObjectPosition *owner_pos;
    ActorRecord *hit_actor;
    ActorRecord *reset_target;
    /* The owner and the nodes that are made here share this temporary. */
    ObjectNodeHeader *node_ref;
    void *target_position;
    void *caster_position_or_star;
    ObjectNodeHeader *effect_object;
    SpriteFrameState *owner_sprite;
    SpriteFrameState *origin_sprite;
    SpriteFrameState *target_sprite;
    u16 flight_ticks;
    u16 x_offset;
    SpriteFrameState *spawn_sprite;
    ActorRecord *hit_target;
    s32 trail_rg_level;
    s32 particle_index;
    s16 finish_tick;
    s32 particle_color;
    s32 part_updated;
    s32 blue_scaled;
    s32 green_scaled;
    s32 red_scaled;
    s32 owner_z;
    s32 effect_z;
    s32 tile_distance;

    owner = effect->spell.caster;
    direction_steps = projectile_direction_steps;
    node_ref = NODE_HEADER(owner);
    owner_node = node_ref;
    caster_position_or_star = owner_node->position;

    switch (effect->spell.phase) {
    case WIND_PROTECT_BEGIN:
        sprite->color.word = COLOR_NEUTRAL;
        sprite->scale_x = sprite->scale_y = ONE;
        effect->sprite_data = projectile_trail_sprite_source;
        sprite->source = &effect->sprite_data;
        facing = owner->creature.facing;
        wind_protection_part_updated[0] = 1;
        effect->direction = FACING_DIRECTION(facing);
        effect->spell.phase += 1;

    /* fallthrough */
    case WIND_PROTECT_AT_CASTER:
        origin_sprite = owner_node->sprite;
        if (get_sprite_attachment_vector(origin_sprite->source, origin_sprite, origin_offset, 0) == NULL) {
            if (!(owner_node->sprite->flags & SPRITE_OFFSCREEN)) {
                return;
            }
        }

        owner_pos = caster_position_or_star;
        position->x.w.i = owner_pos->x.w.i;
        position->y.w.i = owner_pos->y.w.i;
        owner_z = (u16)owner_pos->z.w.i;
        position->z.w.i = owner_z;
        if (!(owner_node->sprite->flags & SPRITE_OFFSCREEN)) {
            position->x.w.i += origin_offset[0];
            position->y.w.i += origin_offset[1];
            effect_z = (u16)position->z.w.i + origin_offset[2];
            position->z.w.i = effect_z;
        } else {
            position->z.w.i = owner_z - 64;
        }

        if (!(*effect->spell.context & ACTION_SPELL_RELEASED)) {
            return;
        }

        if (!(effect->flags & 4)) {
            effect_object = NODE_HEADER(effect);
            register_node(effect_object, project_sprite_chain);
            sprite->tpage_abr = BLEND_ADD;
            sprite->color.c.r = sprite->color.c.g = COLOR_NEUTRAL_LEVEL;
            sprite->color.c.b = 0x20;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            effect->flags |= 4;
        }

        hit_target = owner->creature.target;
        flight_ticks = 16;
        if (hit_target != NULL) {
            ObjectPosition *tpos;
            s32 owner_tile;

            target_position = NODE_HEADER(hit_target)->position;
            tpos = target_position;
            effect->target_x = tpos->x.w.i;
            effect->target_y = tpos->y.w.i;
            effect->target_z = tpos->z.w.i - (entity_height_offsets[owner->creature.target->creature.species] + 32);
            owner_sprite = NODE_HEADER(owner)->sprite;
            effect->next_tile_x = owner_sprite->tile_x + dir_step_x[effect->direction];
            effect->next_tile_y = owner_sprite->tile_y + dir_step_y[effect->direction];
            tile_distance = owner->creature.target_tile_x;
            owner_tile = owner_sprite->tile_x;
            if (tile_distance != owner_tile) {
                tile_distance -= owner_tile;
            } else {
                tile_distance = owner->creature.target_tile_y;
                owner_tile = owner_sprite->tile_y;
                tile_distance -= owner_tile;
            }
            if (tile_distance < 0) {
                tile_distance = -tile_distance;
            }
            effect->travel_ticks = tile_distance * 2 - 1;
        } else {
            s16 travel_ticks;
            u16 y_step;

            effect->travel_ticks = flight_ticks;
            x_offset = direction_steps.p[effect->direction].x << 4;
            effect->target_x = position->x.w.i + x_offset;
            y_step = direction_steps.p[effect->direction].y;
            travel_ticks = (u8)effect->travel_ticks;
            travel_ticks = (s8)travel_ticks;
            effect->target_y = position->y.w.i + y_step * travel_ticks;
            effect->target_z = owner->creature.ground_height - 80;
        }

        position->velocity_x.v = direction_steps.p[effect->direction].x << 16;
        position->velocity_y.v = direction_steps.p[effect->direction].y << 16;
        position->velocity_z.v = ((effect->target_z << 16) - position->z.v) / effect->travel_ticks;
        effect->timer = 0;
        effect->spell.phase += 1;
        return;

    case WIND_PROTECT_FLY:
        trail_rg_level = 0x60;
        do {
            ProjectileTrailFlashBody *flash;
            node_ref = alloc_flagged_object_node(NODE_WITH_SPRITE);
            flash_node = node_ref;
            flash = NODE_BODY(flash_node);
            if (flash_node != NULL) {
                ObjectPosition *spawn_pos;

                flash->remaining_ticks = 8;
                flash->duration = 8;
                flash_node->update_callback = update_projectile_trail_flash;
                register_node(flash_node, project_sprite_chain);

                spawn_sprite = flash_node->sprite;

                spawn_sprite->tpage_abr = BLEND_ADD;
                spawn_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                spawn_pos = flash_node->position;
                spawn_pos->x.w.i = position->x.w.i;
                spawn_pos->y.w.i = position->y.w.i;
                spawn_pos->z.w.i = position->z.w.i;
                spawn_sprite = flash_node->sprite;
                spawn_sprite->scale_x = spawn_sprite->scale_y = ONE;
                spawn_sprite->color.c.r = spawn_sprite->color.c.g = trail_rg_level;
                spawn_sprite->color.c.b = 0x10;
                flash->base_blue = 0x10;
                flash->base_red = flash->base_green = trail_rg_level;
                flash->texture = projectile_trail_sprite_source;
                spawn_sprite->source = &flash->texture;
            }

            if (is_over_floor_gap_without_target(position->x.w.i, position->y.w.i, position->z.w.i,
                                                 owner->creature.target) != 0) {
                effect->spell.phase = WIND_PROTECT_FINISH;
                effect->timer = 0;
                sprite->flags |= SPRITE_HIDDEN;
                return;
            }

            effect->travel_ticks--;
            if (effect->travel_ticks <= 0) {
                if (owner->creature.target != NULL) {
                    ObjectPosition *tpos;

                    effect->spell.phase = WIND_PROTECT_ARRIVE;
                    effect->timer = 0;
                    target_position = NODE_HEADER(owner->creature.target)->position;
                    tpos = target_position;
                    position->x.w.i = tpos->x.w.i;
                    position->y.w.i = tpos->y.w.i;
                    position->z.w.i = effect->target_z;
                    play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
                    return;
                }
                effect->spell.phase = WIND_PROTECT_FINISH;
                effect->timer = 0;
                sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0;
                sprite->flags |= SPRITE_HIDDEN;
                return;
            }

            position->velocity_x.v = ((effect->target_x << 16) - position->x.v) / effect->travel_ticks;
            position->velocity_y.v = ((effect->target_y << 16) - position->y.v) / effect->travel_ticks;
            position->velocity_z.v = ((effect->target_z << 16) - position->z.v) / effect->travel_ticks;
            position->x.v += position->velocity_x.v;
            position->y.v += position->velocity_y.v;
            position->z.v += position->velocity_z.v;
        } while (1);

    case WIND_PROTECT_ARRIVE:
        if (effect->impact_phase == DEOWALL_FRAME_BASE_U) {
            effect->impact_phase = DEOWALL_FRAME_U_PLUS_24;
            effect->sprite_data.rect.u0 += 24;
        } else {
            effect->impact_phase = DEOWALL_FRAME_BASE_U;
            effect->sprite_data.rect.u0 -= 24;
        }

        node_ref = alloc_flagged_object_node(NODE_WITH_SPRITE);
        star_node = node_ref;
        caster_position_or_star = NODE_BODY(star_node);
        if (star_node != NULL) {
            ObjectPosition *spawn_pos;
            StarSequenceBody *star = caster_position_or_star;
            star->frame = 8;
            star->initial_count = 8;
            star->radius = 48;
            star->base_angle = -0xDE;
            star_node->update_callback = update_deowall_star_edges;
            spawn_sprite = star_node->sprite;
            spawn_sprite->tpage_abr = BLEND_ADD;
            spawn_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            spawn_pos = star_node->position;
            spawn_pos->x.w.i = position->x.w.i;
            spawn_pos->y.w.i = position->y.w.i;
            spawn_pos->z.w.i = position->z.w.i;
            star->texture = mesh_edge_payload_template;
            spawn_sprite->source = &star->texture;
        }
        effect->red = effect->green = effect->blue = 0;
        effect->spell.phase = WIND_PROTECT_SPLASH;
        effect->timer = 0;
        return;

    case WIND_PROTECT_SPLASH:
        effect->timer++;
        if (effect->timer < 20) {
            sprite->color.c.r = ((20 - effect->timer) * DEOWALL_YELLOW_RG) / 20;
            sprite->color.c.g = ((20 - effect->timer) * DEOWALL_YELLOW_RG) / 20;
            sprite->color.c.b = ((20 - effect->timer) * DEOWALL_YELLOW_BLUE) / 20;
            if (effect->impact_phase == DEOWALL_FRAME_BASE_U) {
                effect->impact_phase = DEOWALL_FRAME_U_PLUS_24;
                effect->sprite_data.rect.u0 += 24;
            } else {
                effect->impact_phase = DEOWALL_FRAME_BASE_U;
                effect->sprite_data.rect.u0 -= 24;
            }

            for (particle_index = 0; particle_index < 4; particle_index++) {
                create_terrain_seeking_colored_point(NODE_HEADER(effect), effect->direction, 0x0020E0E0,
                                                     (rand() & 0xFF) | 0x80, 0, 0, 0);
            }
            return;
        }

        effect->timer = 0;
        effect->spell.phase += 1;
        return;

    case WIND_PROTECT_BRIGHTEN:
        effect->timer++;
        blue_scaled = effect->timer * DEOWALL_YELLOW_BLUE;
        effect->blue = blue_scaled / 40;
        green_scaled = effect->timer * 8;
        green_scaled = (green_scaled - effect->timer) * 32;
        effect->green = green_scaled / 40;
        red_scaled = effect->timer * 8;
        red_scaled = (red_scaled - effect->timer) * 32;
        effect->red = red_scaled / 40;

        target_position = NODE_HEADER(owner->creature.target)->position;
        for (particle_index = 0; particle_index < 2; particle_index++) {
            ObjectPosition *tpos = target_position;
            particle_color = (effect->blue << 16) + (effect->green << 8) + effect->red;
            create_random_radial_vector_effect(
                (entity_height_offsets[owner->creature.target->creature.species] >> 1) + 4, particle_color, 0x80,
                tpos->x.w.i, tpos->y.w.i,
                tpos->z.w.i - (entity_height_offsets[owner->creature.target->creature.species] >> 1));
        }
        if (effect->timer >= 40) {
            effect->timer = 0;
            effect->spell.phase += 1;
            return;
        }
        return;

    case WIND_PROTECT_TINT_TARGET:
        effect->timer++;
        if (effect->timer >= 36) {
            effect->blue = ((70 - effect->timer) * DEOWALL_YELLOW_BLUE) / 35;
            effect->green = ((70 - effect->timer) * DEOWALL_YELLOW_RG) / 35;
            effect->red = ((70 - effect->timer) * DEOWALL_YELLOW_RG) / 35;
        }

        target_position = NODE_HEADER(owner->creature.target)->position;
        for (particle_index = 0; particle_index < 2; particle_index++) {
            ObjectPosition *tpos = target_position;
            particle_color = (effect->blue << 16) + (effect->green << 8) + effect->red;
            create_random_radial_vector_effect(
                (entity_height_offsets[owner->creature.target->creature.species] >> 1) + 4, particle_color, 0x80,
                tpos->x.w.i, tpos->y.w.i,
                tpos->z.w.i - (entity_height_offsets[owner->creature.target->creature.species] >> 1));
        }

        hit_actor = owner->creature.target;
        hit_actor->creature.state_flags |= ACTOR_NO_STATUS_TINT;
        target_sprite = NODE_HEADER(hit_actor)->sprite;
        if (effect->timer >= 36) {
            target_sprite->color.c.r -= 3;
            target_sprite->color.c.g -= 3;
            target_sprite->color.c.b += 2;
        } else {
            target_sprite->color.c.r += 3;
            target_sprite->color.c.g += 3;
            target_sprite->color.c.b -= 2;
        }
        if (effect->timer < 70) {
            return;
        }

        reset_target = owner->creature.target;
        target_sprite = NODE_HEADER(reset_target)->sprite;
        reset_target->creature.state_flags &= ~ACTOR_NO_STATUS_TINT;
        target_sprite->color.c.r = target_sprite->color.c.g = target_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        apply_wind_protection_unless_reflected(owner->creature.target, effect->spell.variant, owner);
        effect->timer = 20;
        effect->spell.phase += 1;
        return;

    case WIND_PROTECT_FINISH:
        finish_tick = (u16)effect->timer;
        effect->timer = finish_tick + 1;
        if (finish_tick < 21) {
            return;
        }
        part_updated = wind_protection_part_updated[0];
        effect->timer = finish_tick;
        if (part_updated == 0) {
            g_dungeon_status.active_actor = NULL;
            NODE_MARK_REMOVE(effect);
            return;
        }
        wind_protection_part_updated[0] = 0;

        return;
    default:
        return;
    }
}
