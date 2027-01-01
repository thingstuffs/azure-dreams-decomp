#include "sdk/libc.h"
#include "shared/dungeon_effect_views.h"
#include "dungeon/effect/shaded_quad_scratch.h"
/* Death effect projection, motion, fading, and object creation. */
#include "shared/object_node.h"
#include "dungeon/monster/death.h"
#include "dungeon/effect/particle/spell_particles.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"

/* Project the chain and queue one additive pixel for each point within the ordering table's depth range. */
s32 build_projected_tile_packets(PointRecord *point, ObjectPosition *position, struct SpriteFrameState *unused_sprite) {
    ShadedQuadScratch *scratch = SHADED_QUAD_SCRATCH;
    GameWork *globals = &g_game_work;
    GpuContext *render_state = globals->draw_buffer;
    PointPacket *first_packet = render_state->packetCursor;
    PointPacket *packet;
    s32 ot_index;

    scratch->ordering_table = &render_state->orderTag[GPU_ORDER_DEPTH_BASE];
    scratch->packet_cursor = first_packet;
    for (;;) {
        ObjectNodeHeader *next_node;

        scratch->position.vx = position->x.w.i;
        packet = scratch->packet_cursor;
        scratch->position.vy = position->y.w.i;
        scratch->position.vz = position->z.w.i;

        scratch->packet_cursor = packet + 1;
        ot_index = RotTransPers(&scratch->position, &packet->xy,
                                &scratch->depth_cue, &scratch->gte_flag);
        scratch->ot_index = ot_index;

        if ((u32)ot_index < GPU_ORDER_DEPTH_LIMIT) {
            DR_MODE *mode_packet;
            u8 r;
            u8 g;
            u8 b;

            packet->color.word = point->color;
            setlen(packet, GPU_TILE_1_LENGTH);
            r = packet->color.c.r;
            g = packet->color.c.g;
            b = packet->color.c.b;
            packet->color.c.r = r;
            packet->color.c.g = g;
            packet->color.c.b = b;
            packet->color.c.cd = GPU_TILE_1 | GPU_CODE_SEMI_TRANS;

            addPrim(&scratch->ordering_table[scratch->ot_index], packet);

            mode_packet = scratch->packet_cursor;
            scratch->packet_cursor = mode_packet + 1;
            SetDrawMode(mode_packet, 0, GPU_DITHER_OFF, GetTPage(TEXTURE_4BIT, BLEND_RATE_ADD, 0, 0), NULL);

            addPrim(&scratch->ordering_table[scratch->ot_index], mode_packet);
        }

        next_node = NODE_HEADER(point)->chain_next;

        if (next_node == NULL)
            break;
        point = NODE_BODY(next_node);
        position = next_node->position;
    }

    globals->draw_buffer->packetCursor = scratch->packet_cursor;
    return 0;
}

/* Accelerate the point inward and fade it. Remove it when both horizontal distances are below 16 units or the fade
 * runs out. */
void update_effect_toward_target(ParentReturnEffectBody *effect, ObjectPosition *position) {
    s16 fade_level;
    s32 scaled_red;
    s32 scaled_green;
    s32 x_distance;
    s32 y_distance;
    s32 scaled_blue;

    position->x.v += effect->velocity_x;
    position->y.v += effect->velocity_y;
    position->z.v += effect->velocity_z;
    effect->velocity_x += effect->acceleration_x;
    effect->velocity_y += effect->acceleration_y;
    effect->velocity_z += effect->acceleration_z;
    x_distance = abs(effect->target_x - position->x.w.i);
    if (x_distance < 16) {
        y_distance = abs(effect->target_y - position->y.w.i);
        if (y_distance < 16) {
            NODE_MARK_REMOVE(effect);
        }
    }
    scaled_red = (u8)effect->base_color * effect->fade_level;
    effect->color.c.r = scaled_red / 256;
    scaled_green = (u8)(effect->base_color >> 8) * effect->fade_level;
    effect->color.c.g = scaled_green / 256;
    scaled_blue = (u8)(effect->base_color >> 16) * effect->fade_level;
    effect->color.c.b = scaled_blue / 256;
    fade_level = effect->fade_level - 8;
    effect->fade_level = fade_level;
    effect->output_color = effect->color.word;
    if (fade_level <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Moves the effect with halved velocity each frame, fades its color, and removes it when its timer
 * expires. */
void update_damped_motion_and_fade_effect(DampedFadeBody *effect, ObjectPosition *motion) {
    s32 red, green, blue;
    s16 remaining;
    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
    motion->z.v += motion->velocity_z.v;
    motion->velocity_x.v /= 2;
    motion->velocity_y.v /= 2;
    motion->velocity_z.v /= 2;
    red = effect->base_color.c.r * effect->remaining;
    effect->current.c.r = red / effect->total;
    green = effect->base_color.c.g * effect->remaining;
    effect->current.c.g = green / effect->total;
    blue = effect->base_color.c.b * effect->remaining;
    effect->current.c.b = blue / effect->total;
    remaining = --effect->remaining;
    effect->color = effect->current.word;
    if (remaining <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Creates a fading point effect at an offset from a spot 100 units above its parent, flying in toward that spot. */
void create_parent_return_effect(
    ObjectNodeHeader *parent_obj, s16 effect_param, s32 color, s16 fade_level,
    s16 offset_x, s16 offset_y, s16 offset_z) {
    ObjectNodeHeader *effect;
    ParentReturnEffectBody *effect_data;

    effect = alloc_list_node(NODE_WITH_PLAIN_SPRITE | NODE_EVICTABLE, &parent_obj->next);
    if (effect != NULL) {
        effect->update_callback = update_effect_toward_target;

        effect->position->x.w.i =
            parent_obj->position->x.w.i + offset_x;
        effect->position->y.w.i =
            parent_obj->position->y.w.i + offset_y;
        effect->position->z.w.i =
            parent_obj->position->z.w.i + offset_z - 100;

        effect_data = NODE_BODY(effect);
        effect_data->target_x = parent_obj->position->x.w.i;
        effect_data->target_y = parent_obj->position->y.w.i;
        effect_data->target_z = parent_obj->position->z.w.i;

        effect_data->velocity_x = -(offset_x << 16) / (fade_level / 8) / 2;
        effect_data->velocity_y = -(offset_y << 16) / (fade_level / 8) / 2;
        effect_data->velocity_z = -(offset_z << 16) / (fade_level / 8) / 2;

        effect_data->acceleration_x = -(offset_x << 16) / (fade_level / 8) / 4;
        effect_data->acceleration_y = -(offset_y << 16) / (fade_level / 8) / 4;
        effect_data->acceleration_z = -(offset_z << 16) / (fade_level / 8) / 4;

        effect_data->unk_14 = effect_param;
        effect_data->fade_level = fade_level;
        register_node(effect, build_projected_tile_packets);
        effect_data->base_color = color;
        effect_data->output_color = color;
    }
}

/* Creates a short-lived colored point effect offset from its owner with randomized velocity. */
void spawn_parent_offset_random_motion_effect(ObjectNodeHeader *parent, s16 angle, s32 color,
                                              s32 unused_arg, s16 offset_x, s16 offset_y, s16 offset_z) {
    DampedFadeBody *effect_data;
    ObjectNodeHeader *effect;

    effect = alloc_list_node(NODE_WITH_PLAIN_SPRITE | NODE_EVICTABLE, &parent->next);
    if (effect != NULL) {
        effect->update_callback = update_damped_motion_and_fade_effect;
        effect->position->x.w.i = parent->position->x.w.i + offset_x;
        effect->position->y.w.i = parent->position->y.w.i + offset_y;
        effect->position->z.w.i = parent->position->z.w.i + offset_z - 100;
        effect->sprite->depth_bias = 6;
        effect->position->velocity_x.v = ((rand() & 0x7FFF) - 0x4000) << 7;
        effect->position->velocity_y.v = ((rand() & 0x7FFF) - 0x4000) << 7;
        effect_data = NODE_BODY(effect);
        effect->position->velocity_z.v = ((rand() & 0x7FFF) - 0x4000) << 7;
        effect_data->angle = angle;
        effect_data->remaining = 5;
        effect_data->total = 5;
        register_node(effect, build_projected_tile_packets);
        effect_data->base_color.word = color;
        effect_data->color = color;
    }
}

/* Shrinks and rotates the effect, updates its color and projected depth, and removes it when its timer
 * expires. */
void update_shrinking_fading_death_effect(DeathShrinkFadeBody *effect, ObjectPosition *position,
                                          SpriteFrameState *sprite) {
    DepthProjectionWork projection;

    sprite->scale_x -= 500;
    sprite->scale_y -= 500;
    sprite->angle_z += 400;

    sprite->color.c.r =
        effect->base_red *
        (effect->duration - effect->ticks_left) /
        effect->duration;
    sprite->color.c.g =
        effect->base_green *
        (effect->duration - effect->ticks_left) /
        effect->duration;
    sprite->color.c.b =
        effect->base_blue *
        (effect->duration - effect->ticks_left) /
        effect->duration;

    projection.position.vx = position->x.w.i;
    projection.position.vy = position->y.w.i;
    projection.position.vz = position->z.w.i;
    sprite->depth_bias =
        RotTransPers(&projection.position, &projection.screen_xy, &projection.depth_cue, &projection.gte_flag) - 8;

    effect->ticks_left--;
    if (effect->ticks_left <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}
