/* Create rotating quads, scattered sprites and jittering copies. Fade and draw the trail created by update_viper_attack. */
/* Create and draw rotating quads, scattered sprites, jittering copies and the Viper trail. */
#include "shared/gpu_packets.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_sprite_data.h"
#include "sdk/libc.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/particle/group_callback_bodies.h"
#include "dungeon/effect/particle/create_two_row_object_group.h"
#include "shared/object_node.h"
#include "common.h"
#include "engine/node/registration.h"
#include "engine/node/allocation.h"
#include "slus.h"
#include "dungeon/level.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "engine/graphics.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"
#include "shared/slus_callbacks.h"
#include "sdk/libgte_matrix.h"
#include "sdk/libgte.h"
#include "dungeon/effect.h"

enum {
    JITTER_GROUP_TINT = 0,
    JITTER_GROUP_REGISTER = 1,
    JITTER_GROUP_ANIMATE = 2
};
#define ROTATING_QUAD_EDGES 2

/* Values of TwoRowObjectGroupBody.color_phase. */
enum TwoRowColorPhase {
    TWO_ROW_INIT = 0, /* Start at black with additive blending and immediately apply the first brightening step */
    /* Brighten by 36 per channel until overflow, then set white and switch to quarter additive blending */
    TWO_ROW_BRIGHTEN = 1,
    /* Dim white by 16 per channel until red reaches 127, then reset to gray 160 for the final fade */
    TWO_ROW_DIM = 2,
    /* Reduce the fade step to eight per channel and remove the quad when its color falls below black */
    TWO_ROW_FADE_OUT = 3,
};

/* Creates up to two sets of eight quads spaced evenly around a point, in the palette picked by the second argument. */
void create_two_row_object_group(SVECTOR *origin, s16 palette_index) {
    s32 row = 1;
    s32 column;
    do {
        for (column = DIRECTION_COUNT - 1; column >= 0; column--) {
            ObjectNodeHeader *object = alloc_flagged_object_node(NODE_SPRITE);
            if (object != NULL) {
                TwoRowObjectGroupBody *body = NODE_BODY(object);
                body->color_phase = TWO_ROW_INIT;
                body->countdown = 32;
                body->row = row;
                body->angle = (column << DIRECTION_SHIFT) + (row == 0 ? 0x100 : 0);
                body->origin = *origin;
                body->clut = GetClut(palette_index << PALETTE_BLOCK_SHIFT, EFFECT_PALETTE_ROW_Y);
                object->update_callback = update_rotating_effect_vertices;
                register_node(object, draw_linked_textured_quads);
            }
        }
        row--;
    } while (row >= 0);
}

/* Build textured quad packets from a linked list and insert them into the ordering table. */
s32 draw_linked_textured_quads(TwoRowObjectGroupBody *first_quad, ObjectPosition *unused_position,
                               SpriteFrameState *unused_sprite) {
    TwoRowObjectGroupBody *quad_data;
    PolyFT4 *packet;
    GameWork *render_state;
    s32 scratch[1];
    s32 depth;
    ObjectNodeHeader *link;
    s32 tile_index;
    s32 u_offset;
    s8 u_left;
    s8 u_right;
    s32 v_offset;
    s8 v_top;
    s8 v_bottom;

    quad_data = first_quad;
    render_state = &g_game_work;

    do {
        packet = render_state->draw_buffer->packetCursor;
        render_state->draw_buffer->packetCursor = packet + 1;

        depth = RotTransPers(&quad_data->points[0],
                             &packet->xy0, scratch, scratch);
        depth += RotTransPers(&quad_data->points[1],
                              &packet->xy1, scratch, scratch);
        depth += RotTransPers(&quad_data->points[2],
                              &packet->xy2, scratch, scratch);
        depth += RotTransPers(&quad_data->points[3],
                              &packet->xy3, scratch, scratch);
        depth = (depth >> 2) - 8;

        if ((u32)depth < GPU_ORDER_DEPTH_LIMIT) {
            scratch[0] = 0xFF - (s16)quad_data->countdown;
            packet->colorCode = quad_data->color.word;
            SetPolyFT4(packet);
            SetSemiTrans(packet, GPU_SEMITRANS_ON);

            packet->tpage = quad_data->tpage;
            packet->clut = quad_data->clut;

            tile_index = (s16)quad_data->countdown % 8;
            scratch[0] = tile_index;

            u_offset = (tile_index % 4) << 5;
            u_left = u_offset - EFFECT_STRIP_U_ORIGIN;
            u_right = u_offset - 97;
            packet->u0 = packet->u1 = u_left;
            packet->u2 = packet->u3 = u_right;

            v_offset = (scratch[0] / 4) << 5;
            v_top = v_offset + 64;
            v_bottom = v_offset + 95;
            packet->v0 = packet->v2 = v_top;
            packet->v1 = packet->v3 = v_bottom;

            addPrim(&render_state->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + depth], packet);
        }

        link = NODE_HEADER(quad_data)->chain_next;
        if (link == NULL) {
            break;
        }
        quad_data = NODE_BODY(link);
    } while (1);

    return 0;
}

typedef struct WorkBlock {
    SVECTOR *source_vertices;
    SVECTOR *dest_vertices;
    s32 rot_xy;
    u16 rot_z;
    s32 trans_xy;
    s32 trans_z_word;
    s16 vertex_count;
    s16 rotation_mode;
    u8 pad_1C[4];
    SVECTOR vertices[2];
} WorkBlock;

/* Update the effect vertices, animate their color, and advance the rotation. */
void update_rotating_effect_vertices(TwoRowObjectGroupBody *effect_data) {
    WorkBlock work;
    s32 corner_index_or_angle_step;
    s32 color_step;
    s32 color;
    s32 fade_step;
    s32 color_countdown_or_angle;
    s32 angle;
    s32 row;
    s32 scaled_countdown;
    s32 tpage;
    s32 countdown;
    s32 state;

    work.vertices[0].vx = work.vertices[1].vx = 0;
    if (effect_data->row != 0) {
        work.vertices[0].vy = 48;
        work.vertices[1].vy = effect_data->countdown + 48;
    } else {
        countdown = effect_data->countdown;
        work.vertices[1].vy = 48;
        work.vertices[0].vy = (countdown * 2) + 64;
    }
    work.vertices[0].vz = rsin(((s16)effect_data->countdown - 32) << 6) >> 6;
    work.source_vertices = work.vertices;
    work.vertices[1].vz = 0;
    work.vertex_count = 2;
    angle = (u16)effect_data->angle;
    work.rot_xy = 0;
    work.trans_z_word = 0;
    work.trans_xy = 0;
    work.rotation_mode = VERTEX_ROT_MATRIX;
    work.rot_z = angle;
    for (corner_index_or_angle_step = 0; corner_index_or_angle_step < ROTATING_QUAD_EDGES;
         corner_index_or_angle_step++) {
        work.dest_vertices = &effect_data->points[corner_index_or_angle_step * 2];
        transform_rotated_vertices(&work);
        work.rot_z += ANGLE_STEP;
    }

    for (corner_index_or_angle_step = 3; corner_index_or_angle_step >= 0; corner_index_or_angle_step--) {
        effect_data->points[corner_index_or_angle_step].vx += effect_data->origin.vx;
        effect_data->points[corner_index_or_angle_step].vy += effect_data->origin.vy;
        effect_data->points[corner_index_or_angle_step].vz += effect_data->origin.vz;
    }

    state = (s16)effect_data->color_phase;
    switch (state) {
    case TWO_ROW_INIT:
        effect_data->color.word = 0;
        effect_data->tpage = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, PARTICLE_PAGE_X, PARTICLE_PAGE_Y);
        effect_data->color_step = 0x242424;
        effect_data->color_phase++;
    /* fallthrough */
    case TWO_ROW_BRIGHTEN:
        effect_data->color.word += effect_data->color_step;
        color_step = 0;
        if (effect_data->color.c.cd != 0) {
            tpage = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD_QUARTER, PARTICLE_PAGE_X, PARTICLE_PAGE_Y);
            color = COLOR_WHITE;
            color_step = 0x101010;
            state = effect_data->color_phase;
            effect_data->tpage = tpage;
            effect_data->color.word = color;

            effect_data->color_step = color_step;
            state += 1;
            effect_data->color_phase = state;
        }
        break;
    case TWO_ROW_DIM:
        effect_data->color.word -= effect_data->color_step;
        color_step = 0;
        if ((u8)effect_data->color.word == 0x7F) {
            tpage = GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD_QUARTER, PARTICLE_PAGE_X, PARTICLE_PAGE_Y);
            color = 0xA0A0A0;
            color_step = 0x101010;
            state = effect_data->color_phase;
            effect_data->tpage = tpage;
            effect_data->color.word = color;

            effect_data->color_step = color_step;
            state += 1;
            effect_data->color_phase = state;
        }
        break;
    case TWO_ROW_FADE_OUT:
        color_step = effect_data->color_step;
        color_countdown_or_angle = effect_data->color.word - color_step;
        effect_data->color.word = color_countdown_or_angle;
        fade_step = effect_data->color_step;
        if (fade_step > 0x80808) {
            effect_data->color_step = fade_step + 0xFFFEFEFF;
        }
        if ((s32)effect_data->color.word < 0) {
            effect_data->color.word = 0;
            NODE_MARK_REMOVE(effect_data);
        }
        break;
    }

    scaled_countdown = effect_data->countdown;
    scaled_countdown <<= 16;
    color_countdown_or_angle = scaled_countdown >> 14;
    scaled_countdown >>= 17;
    corner_index_or_angle_step = color_countdown_or_angle + scaled_countdown;
    row = effect_data->row;
    color_countdown_or_angle = effect_data->angle;
    if (row == 0) {
        color_countdown_or_angle -= corner_index_or_angle_step;
    } else {
        color_countdown_or_angle += corner_index_or_angle_step;
    }
    effect_data->angle = color_countdown_or_angle;
    effect_data->countdown--;
}

/* Starts a task that creates sprites scattered around the source for the given time. */
void create_scattered_sprite_spawner(ObjectPosition *source_pos, s16 ticks_left) {
    ScatteredObjectSpawnerBody *body;
    ObjectNodeHeader *object;

    object = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
    if (object != NULL) {
        object->update_callback = spawn_scattered_timed_objects;
        object->position->x.w.i = source_pos->x.w.i;
        object->position->y.w.i = source_pos->y.w.i;
        body = NODE_BODY(object);
        object->position->z.w.i = source_pos->z.w.i;
        body->ground_height = sample_terrain_surface_height(source_pos->x.w.i, source_pos->y.w.i,
                                                            source_pos->z.w.i - 128);
        body->ticks_left = ticks_left;
    }
}

/* Spawns up to 13 scattered objects and marks the owner finished when its timer expires. */
void spawn_scattered_timed_objects(ScatteredObjectSpawnerBody *owner, ObjectPosition *position) {
    s32 remaining;
    SpriteSourceEntry *sprite_entry;
    ObjectNodeHeader *object;
    SpriteFrameState *sprite;
    ScatteredTimedEffectBody *body;
    ScatteredTimedEffectBody *timed;
    s32 offset_roll_a;
    s32 spread_roll_b;
    s32 spread_roll_a;
    s32 divisor;
    s32 height_delta;
    void *source;
    u16 target_height;
    ObjectPosition *child_position;

    remaining = 12;
    sprite_entry = &secondary_sprite;
    while (remaining >= 0) {
        object = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
        if (object != NULL) {
            s32 offset_roll_b;
            s32 offset_sum;

            object->update_callback = update_timed_effect_animation;
            register_node(object, project_sprite_chain);
            sprite = object->sprite;
            body = NODE_BODY(object);

            offset_roll_a = rand();
            offset_roll_b = rand();
            child_position = object->position;
            offset_sum = offset_roll_a % 64 + offset_roll_b % 64 - 64;
            child_position->x.w.i =
                position->x.w.i + offset_sum / 2;

            spread_roll_a = rand();
            spread_roll_b = rand();
            object->position->y.w.i =
                position->y.w.i + (spread_roll_a % 64 + spread_roll_b % 64 - 64) / 2;

            object->position->z.w.i = owner->ground_height;
            timed = body;
            timed->spawner_z = position->z.w.i;

            divisor = (rand() & 3) + 4;
            height_delta = position->z.v;
            height_delta -= owner->ground_height << 16;
            object->position->velocity_z.v = height_delta / divisor;

            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            sprite->scale_x = ONE;
            sprite->scale_y = ONE / 8;
            if (rand() & 1) {
                sprite->flags |= SPRITE_FLIP_X;
            }
            sprite->tpage_abr = BLEND_ADD_QUARTER;
            sprite->color.word = 0xC06060;
            sprite->frame_entry = sprite_entry;
            source = sprite_entry->source;
            sprite->frame_index = 0;
            sprite->frame_ticks = 0;
            sprite->source = source;
            target_height = position->z.w.i;
            timed->ticks_left = 4;
            timed->spawner_z = target_height;
        }
        remaining--;
    }

    owner->ticks_left--;
    if (owner->ticks_left <= 0) {
        NODE_MARK_REMOVE(owner);
    }
}

/* ScatteredTimedEffectBody.phase controls how a scattered sprite rises and expires. */
enum ScatterPhase {
    SCATTER_STRETCH = 0, /* Narrow and stretch the sprite until its first countdown ends */
    SCATTER_ACCELERATE_UP = 1, /* Dim and accelerate upward until the sprite rises above its source */
    SCATTER_COAST = 2, /* Keep moving and animating for four ticks, then remove the sprite */
};

/* Updates a timed effect's animation and motion, marking it for removal when finished. */
void update_timed_effect_animation(ScatteredTimedEffectBody *effect, ObjectPosition *position,
                                   SpriteFrameState *sprite) {
    s32 phase;
    s32 end_delay;
    s16 ticks_left;

    phase = effect->phase;
    ticks_left = effect->ticks_left - 1;
    effect->ticks_left = ticks_left;
    switch (phase) {
    case SCATTER_STRETCH:
        sprite->scale_x -= (rand() & 0xFF) + 0x300;
        sprite->scale_y += (rand() & 0xFF) + 0x200;
        if ((s16)effect->ticks_left > 0) {
            break;
        }
        effect->phase++;
        break;

    case SCATTER_ACCELERATE_UP:
        sprite->color.word += 0xFFF3F3F4;
        position->velocity_z.v -= (rand() & 0xFF) << 10;
        if (position->z.w.i < effect->spawner_z) {
            end_delay = 4;
            effect->ticks_left = end_delay;
            effect->phase++;
        }
        break;

    case SCATTER_COAST:
        if (ticks_left <= 0) {
            NODE_MARK_REMOVE(effect);
        }
        break;
    }

    if (effect->phase != SCATTER_STRETCH) {
        position->z.v += position->velocity_z.v;
        advance_sprite_animation_and_textures(sprite);
    }
}

/* Creates two groups of four effects using the source position and visual state. */
void create_two_effect_groups(ObjectPosition *position, SpriteFrameState *source_visual, ActorRecord *actor,
                              s16 lifetime) {
    void (*callback)(JitteredGroupEffectBody *, ObjectPosition *, SpriteFrameState *);
    s32 scale;
    s32 effects_left;
    s32 group_step;
    u16 visual_flags;
    u16 source_clut;
    struct SpriteBundle **animation_resource;
    SpriteFrameState *visual;
    JitteredGroupEffectBody *effect_state;
    ObjectNodeHeader *effect;

    group_step = 3;
    callback = update_jittered_effect_modes;
    scale = ONE;
    do {
        effects_left = 3;
        do {
            effect = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
            if (effect != NULL) {
                effect->update_callback = callback;
                visual = effect->sprite;
                /* BYTES: The facing is stored through the node base. A pointer to the body assigned before this store changes the generated code. */
                ((JitteredGroupEffectBody *)NODE_BODY(effect))->facing = actor->creature.facing;
                animation_resource = source_visual->animation_resource;
                visual->scale_y = scale;
                visual->scale_x = scale;
                visual->animation_resource = animation_resource;
                visual_flags = source_visual->flags;
                visual->flags = visual_flags;
                source_clut = source_visual->clut;
                visual->color.word = COLOR_NEUTRAL;
                visual->flags = visual_flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
                visual->clut =
                    (source_clut - CLUT_ROWS(SPRITE_STP_PALETTE_ROWS));
                effect_state = NODE_BODY(effect);
                effect_state->origin = position;
                effect->position->x.w.i =
                    position->x.w.i;
                effect->position->y.w.i =
                    position->y.w.i;
                effect->position->z.w.i =
                    position->z.w.i;
                effect_state->ticks_left = lifetime;
                effect_state->mode = group_step != 0;
                visual->frameTable = source_visual->frameTable;
            }
        } while (--effects_left >= 0);
        group_step -= 3;
    } while (group_step >= 0);
}

/* Jitter the position and advance the effect through its modes and countdown. */
void update_jittered_effect_modes(JitteredGroupEffectBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    u8 *frames;

    position->x.w.i = body->origin->x.w.i + (rand() % 11) - 5;
    position->y.w.i = body->origin->y.w.i + (rand() % 11) - 5;
    position->z.w.i = body->origin->z.w.i + (rand() % 11) - 5;

    switch (body->mode) {
    case JITTER_GROUP_TINT:
        sprite->tpage_abr = BLEND_ADD_QUARTER;
        sprite->color.word = 0x00303030;
        body->mode += 1;
        return;
    case JITTER_GROUP_REGISTER:
        register_node(NODE_HEADER(body), project_sprite_chain);
        frames = sprite->frameTable;
        select_sprite_entry(sprite, frames[VIEW_DIRECTION(body->facing)], 0);
        body->mode += 1;
        return;
    case JITTER_GROUP_ANIMATE:
        advance_sprite_animation_and_textures(sprite);
        body->ticks_left--;
        if (body->ticks_left <= 0) {
            NODE_MARK_REMOVE(body);
        }
    /* fallthrough */
    default:
        return;
    }
}

/* Fades the Viper trail by one color step, and removes it once less than a step is left. */
void fade_and_expire_viper_trail(ViperTrailBody *trail) {
    s32 current = trail->color;
    s32 limit = trail->color_step;

    if (current >= limit) {
        trail->color = current - limit;
        return;
    }
    NODE_MARK_REMOVE(trail);
}

typedef struct {
    SVECTOR point;
    VertexTransformRequest request;
} Transform;
/* Draw linked items as fading textured quads along interpolated, oscillating paths. */
s32 draw_fading_linked_quads(ViperTrailBody *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite) {
    SVECTOR local_vertices[4];
    SVECTOR quad_vertices[4];
    Transform transform;
    s32 projection_scratch;
    s32 quad_index;
    s32 accum_x;
    s32 accum_y;
    s32 accum_z;
    s32 delta_x;
    s32 delta_y;
    s32 delta_z;
    s32 z_phase;
    GameWork *work = &g_game_work;
    for (;;) {
        s32 left_x = -body->width >> 1;
        s32 top_z;
        s32 right_x;
        s32 bottom_z;
        s32 color;
        s32 offset_phase;
        ViperTrailBody *current_item;
        local_vertices[0].vx = local_vertices[1].vx = left_x;
        top_z = -body->height >> 1;
        local_vertices[0].vz = local_vertices[2].vz = top_z;
        right_x = left_x + (u16)body->width;
        local_vertices[2].vx = local_vertices[3].vx = right_x;
        bottom_z = top_z + (u16)body->height;
        local_vertices[1].vz = local_vertices[3].vz = bottom_z;
        local_vertices[0].vy = local_vertices[1].vy = local_vertices[2].vy = local_vertices[3].vy =
            0;
        quad_index = 0;
        current_item = body;
        z_phase = body->vertical.phase;
        offset_phase = body->horizontal.phase;
        color = body->color;
        delta_x = body->endpoints[1].vx - body->endpoints[0].vx;
        delta_y = body->endpoints[1].vy - body->endpoints[0].vy;
        delta_z = body->endpoints[1].vz - body->endpoints[0].vz;
        if (body->segment_count >= 0) {
            accum_x = accum_y = accum_z = 0;
            do {
                PolyFT4 *primitive;
                POLY_GT4 *reservation;
                s32 ordering_index;
                transform.point.vx = (rsin(offset_phase) * current_item->horizontal.amplitude) >> 12;
                transform.point.vy = transform.point.vz = 0;
                transform.request.source = &transform.point;
                transform.request.destination = &transform.point;
                transform.request.rotation.vz = current_item->facing;
                transform.request.translation.vx =
                    current_item->endpoints[0].vx + (accum_x / current_item->segment_count);
                transform.request.translation.vy =
                    current_item->endpoints[0].vy + (accum_y / current_item->segment_count);
                transform.request.translation.vz =
                    (current_item->endpoints[0].vz + (accum_z / current_item->segment_count)) +
                    ((rsin(z_phase) * current_item->vertical.amplitude) >> 12);
                transform.request.count = 1;
                transform.request.rotation_mode = VERTEX_ROT_MATRIX;
                transform_rotated_vertices(&transform.request);
                quad_vertices[0].vx = quad_vertices[1].vx = transform.point.vx - (current_item->width >> 1);
                quad_vertices[2].vx = quad_vertices[3].vx = quad_vertices[0].vx + current_item->width;
                quad_vertices[0].vz = quad_vertices[2].vz = transform.point.vz - (current_item->height >> 1);
                quad_vertices[1].vz = quad_vertices[3].vz = quad_vertices[2].vz + current_item->height;
                quad_vertices[0].vy = quad_vertices[1].vy = quad_vertices[2].vy = quad_vertices[3].vy =
                    transform.point.vy;
                z_phase += current_item->vertical.phase_step;
                primitive = work->draw_buffer->packetCursor;
                offset_phase += current_item->horizontal.phase_step;
                /* The renderer reserves room for a POLY_GT4 per quad. */
                reservation = work->draw_buffer->packetCursor;
                work->draw_buffer->packetCursor = reservation + 1;
                ordering_index = RotTransPers4(&quad_vertices[0], &quad_vertices[1], &quad_vertices[2],
                                               &quad_vertices[3], &primitive->xy0, &primitive->xy1, &primitive->xy2,
                                               &primitive->xy3, &projection_scratch, &projection_scratch) -
                                 8;
                if ((u32)ordering_index < GPU_ORDER_DEPTH_COUNT) {
                    const RECT *texture = &current_item->texture.rect;

                    primitive->colorCode = color;
                    SetPolyFT4((struct POLY_FT4 *)primitive);
                    SetSemiTrans(primitive, GPU_SEMITRANS_ON);
                    primitive->tpage = current_item->tpage;
                    primitive->clut = current_item->clut;
                    primitive->u0 = primitive->u1 = texture->x;
                    primitive->u2 = primitive->u3 = texture->x + texture->w;
                    primitive->v0 = primitive->v2 = texture->y;
                    primitive->v1 = primitive->v3 = texture->y + texture->h;
                    addPrim(&work->draw_buffer->orderTag[GPU_ORDER_DEPTH_BASE + ordering_index], primitive);
                }
                if (color >= 0x80808) {
                    color -= 0x80808;
                }
                accum_z += delta_z;
                accum_y += delta_y;
                accum_x += delta_x;
                quad_index++;
            } while (quad_index <= current_item->segment_count);
        }
        if (NODE_HEADER(body)->chain_next == NULL) {
            break;
        }
        body = NODE_BODY(NODE_HEADER(body)->chain_next);
    }

    return 0;
}

/* Transforms source_vertices using the selected rotation matrix and stores their coordinates. */
void transform_rotated_vertices(void *request) {
    VertexTransformRequest *transform = request;
    struct {
        MATRIX matrix;
        VECTOR output;
    } scratch;
    s32 column_or_flags;
    s32 index;
    s32 last_column_index;
    s32 diagonal_value;
    SVECTOR *source_vertices;
    SVECTOR *destination;
    VECTOR *output_coordinates;

    PushMatrix();
    scratch.matrix.t[0] = transform->translation.vx;
    scratch.matrix.t[1] = transform->translation.vy;
    scratch.matrix.t[2] = transform->translation.vz;
    SetTransMatrix(&scratch.matrix);
    if (transform->rotation_mode == VERTEX_ROT_MATRIX) {
        RotMatrix(&transform->rotation, &scratch.matrix);
    } else {
        index = 2;
        if (transform->rotation_mode != VERTEX_ROT_SKIP_INIT) {
            last_column_index = index;
            diagonal_value = ONE;
            do {
                column_or_flags = last_column_index;
                do {
                    scratch.matrix.m[index][column_or_flags] = (index == column_or_flags) ? diagonal_value : 0;
                    column_or_flags--;
                } while (column_or_flags >= 0);
                index--;
            } while (index >= 0);
            if (transform->rotation_mode == VERTEX_ROT_X_THEN_Y_THEN_Z) {
                RotMatrixX(transform->rotation.vx, &scratch.matrix);
                RotMatrixY(transform->rotation.vy, &scratch.matrix);
                RotMatrixZ(transform->rotation.vz, &scratch.matrix);
            }
        }
    }
    SetRotMatrix(&scratch.matrix);
    index = 0;
    if (transform->count > 0) {
        output_coordinates = &scratch.output;
        do {
            source_vertices = transform->source;
            RotTrans(&source_vertices[index], output_coordinates, &column_or_flags);
            destination = transform->destination;
            destination[index].vx = scratch.output.vx;
            destination = transform->destination;
            destination[index].vy = scratch.output.vy;
            transform->destination[index].vz = scratch.output.vz;
            index++;
            if (index >= transform->count) {
                break;
            }
            output_coordinates = &scratch.output;
        } while (1);
    }
    PopMatrix();
}
