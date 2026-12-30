/* Counts down a radial segment and removes it at expiry. With 15 ticks left, segment zero tries to spawn 81 offset
 * points that rise and fade under damp_rise_and_fade_point. */
#include "dungeon/monster/baloon/teleport_ring_and_rising_points.h"
#include "dungeon/effect/sprite.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "dungeon/effect.h"
#include "dungeon/effect/mesh.h"
#include "dungeon/effect/shade_callbacks_api.h"

/* Creates an object at an offset from its parent and initializes its motion and state. */
void create_offset_sprite_effect(ObjectNodeHeader *parent, s32 color, s16 x_offset, s16 y_offset, s32 z_offset,
                   s32 motion_scale) {
    s32 *z_argument = &z_offset;
    s32 *motion_argument = &motion_scale;
    s32 saved_z_offset = *z_argument;
    s32 saved_motion_scale = *motion_argument;
    s32 scaled_motion;
    SpriteDecayState *object_state;
    ObjectNodeHeader *object;
    ObjectPosition *motion;
    ObjectPosition *x_position;
    ObjectPosition *y_position;
    ObjectPosition *z_position;

    object = allocate_list_node(NODE_WITH_PLAIN_SPRITE | NODE_EVICTABLE, &parent->next);
    if (object != 0) {
        object->update_callback = damp_rise_and_fade_point;
        object->position->x.w.i =
            parent->position->x.w.i;
        object->position->y.w.i =
            parent->position->y.w.i;
        object->position->z.w.i =
            parent->position->z.w.i;
        x_position = object->position;
        x_position->x.w.i += x_offset;
        y_position = object->position;
        y_position->y.w.i += y_offset;
        z_position = object->position;
        scaled_motion = saved_motion_scale << 0x12;
        z_position->z.w.i += saved_z_offset;
        motion = object->position;
        object_state = NODE_BODY(object);
        motion->velocity_x.v = motion->velocity_y.v = 0;
        object->position->velocity_z.v =
            (-0x60000 - scaled_motion);
        object_state->life = 0x14;
        object_state->initial_life = 0x14;
        register_node(object, queue_projected_points_with_additive_blend);
        object_state->initial.word = color;
        object_state->display.word = color;
    }
}

/* Updates effect size and offsets, emits a sequence, and flags expiration. */
void update_radial_effect_segment(RadialEffectSegmentBody *effect, ObjectPosition *position) {
    s16 segment_z;
    s32 index;
    s32 emit_offset;
    u32 origin_speed_z;
    ObjectPosition *origin;

    origin = effect->origin_position;
    if (effect->ticks_remaining >= 0xF) {
        origin_speed_z = origin->velocity_z.v;
        position->velocity_z.v += (s32) (origin_speed_z + (origin_speed_z >> 0x1F)) >> 1;
    }
    segment_z = position->velocity_z.w.i + 0x10;
    effect->z[0] = effect->z[1] = segment_z;
    if ((effect->ticks_remaining < 0x13) && !(effect->ticks_remaining & 1)) {
        for (index = 0; index < 4; index++) {
            if (effect->x[index] < 0) {
                effect->x[index]++;
            }
            if (effect->x[index] > 0) {
                effect->x[index]--;
            }
            if (effect->y[index] < 0) {
                effect->y[index]++;
            }
            if (effect->y[index] > 0) {
                effect->y[index]--;
            }
        }
    }
    if ((effect->ticks_remaining == 0xF) && (effect->segment_index == 0)) {
        index = 0;
        emit_offset = 0;
        do {
            s32 color_or_z_step;

            color_or_z_step = 0xE0E0E0;
                        /*A*/
            create_offset_sprite_effect(NODE_HEADER(effect), color_or_z_step, 0, 0, emit_offset >> 0x10, (s16) index);
            color_or_z_step = -0x40000;
            emit_offset += color_or_z_step;
            index += 1;
        } while (index < 0x51);
    }
    effect->ticks_remaining--;
    if (effect->ticks_remaining <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}
