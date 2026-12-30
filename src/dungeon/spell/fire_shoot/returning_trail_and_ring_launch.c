#include "common.h"
#include "dungeon/effect.h"
#include "dungeon/effect/screen/direction_angles.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "dungeon/effect/sprite.h"
#include "engine/node.h"
#include "engine/scene.h"
#include "sdk/libc.h"

#include "shared/vec3s.h"

#include "dungeon/effect/sprite_effect_count_data.h"
#include "dungeon/player/actor_sprite_sources.h"

static __inline__ u16 segment_angle_bits(u16 raw_angle) {
    return (raw_angle & ANGLE_HALF_TURN) ? (raw_angle | 0xF800) : (raw_angle & ANGLE_HALF_TURN_MASK);
}

/* Across the half-turn boundary keep the current angle's upper four bits. */
static __inline__ s16 match_segment_turn(s16 current, s16 goal) {
    return (current & 0xF000) | (goal & ANGLE_MASK);
}

/* The drawer uses the velocity fields as the other end of the segment. */
static __inline__ void follow_segment_tip(FollowingColorEffect *state, ObjectPosition *pos) {
    if (state->frame & 1) {
        pos->velocity_x.v += (pos->x.v - pos->velocity_x.v) >> 2;
        pos->velocity_y.v += (pos->y.v - pos->velocity_y.v) >> 2;
        pos->velocity_z.v += (pos->z.v - pos->velocity_z.v) >> 2;
    }
}

/* Lead the head of the trail back to the player, start the rings below it and fade each following segment in turn. */
void update_following_color_blend_effect(FollowingColorEffect *body, ObjectPosition *position,
                                         SpriteFrameState *sprite) {
    SVECTOR offset;
    VECTOR delta;
    Vec3s angles_or_target;
    s32 iter;
    u16 fade;
    s16 phase;
    ObjectNodeHeader *node;
    ObjectPosition *target;
    SpriteFrameState *node_sprite;

    sprite_effect_update_count++;
    body->frame++;
    phase = body->phase;

    switch (phase) {
    case SEGMENT_REGISTER:
        register_node(NODE_HEADER(body), draw_linked_segment_aligned_quads);
        body->phase++;
    /* fallthrough */
    case SEGMENT_MOVE:
        node = body->node;
        if (node == NULL) {
            s16 chase_phase = body->chase_phase;

            if (chase_phase == TRAIL_STEER) {
                s32 gap;
                s16 goal_x, goal_y, current_z;

                compute_direction_angles_between_points(
                    position->x.w.i,
                    position->y.w.i,
                    position->z.w.i,
                    body->target_x,
                    body->target_y,
                    body->target_z,
                    &angles_or_target.x);

                body->rotation.vx = segment_angle_bits(body->rotation.vx);
                body->rotation.vy = segment_angle_bits(body->rotation.vy);
                body->rotation.vz = segment_angle_bits(body->rotation.vz);
                angles_or_target.x = segment_angle_bits(angles_or_target.x);
                angles_or_target.y = segment_angle_bits(angles_or_target.y);
                angles_or_target.z = segment_angle_bits(angles_or_target.z);

                gap = abs(angles_or_target.x - body->rotation.vx);
                goal_x = angles_or_target.x;
                if (gap > ANGLE_HALF_TURN) {
                    angles_or_target.x = match_segment_turn(body->rotation.vx, goal_x);
                }
                gap = abs(angles_or_target.y - body->rotation.vy);
                goal_y = angles_or_target.y;
                if (gap > ANGLE_HALF_TURN) {
                    angles_or_target.y = match_segment_turn(body->rotation.vy, goal_y);
                }
                gap = abs(angles_or_target.z - body->rotation.vz);
                current_z = body->rotation.vz;
                if (gap > ANGLE_HALF_TURN) {
                    angles_or_target.z = match_segment_turn(current_z, angles_or_target.z);
                }

                body->rotation.vx += (angles_or_target.x - body->rotation.vx) >> 2;
                body->rotation.vy += (angles_or_target.y - body->rotation.vy) >> 2;
                body->rotation.vz += (angles_or_target.z - body->rotation.vz) >> 2;

                build_offset_transform(&body->rotation, body->speed, &delta);
                position->x.v += delta.vx;
                position->y.v += delta.vy;
                position->z.v += delta.vz;

                body->speed = TRAIL_SPEED;
                body->steps--;
                if (body->steps <= 0) {
                    ObjectPosition *base = &view_reference_entity;
                    angles_or_target.x = base->x.w.i;
                    angles_or_target.y = base->y.w.i;
                    angles_or_target.z = dungeon_player_actor->actor.creature.ground_height - TRAIL_TARGET_HEIGHT;
                    get_sprite_attachment_offset(
                        actor_direction_sprites[VIEW_DIRECTION(dungeon_player_actor->actor.creature.facing)],
                        &reference_tile_object,
                        &offset,
                        0);
                    angles_or_target.x += offset.vx;
                    body->target_x = angles_or_target.x;
                    angles_or_target.y += offset.vy;
                    body->target_y = angles_or_target.y;
                    angles_or_target.z += offset.vz;
                    body->target_z = angles_or_target.z;
                    body->chase_phase = TRAIL_RETURN;
                    body->steps = TRAIL_RETURN_STEPS;
                }
                if (sprite->color.c.r < COLOR_NEUTRAL_LEVEL) {
                    sprite->color.word += TRAIL_RGB_STEP;
                }
            } else if (chase_phase == TRAIL_RETURN) {
                if (body->steps > 0) {
                    position->x.w.i += (body->target_x - position->x.w.i) / body->steps;
                    position->y.w.i += (body->target_y - position->y.w.i) / body->steps;
                    position->z.w.i += (body->target_z - position->z.w.i) / body->steps;
                }
                body->steps--;
                if (body->steps <= 0) {
                    body->steps = 0;
                    position->x.w.i = body->target_x;
                    position->y.w.i = body->target_y;
                    position->z.w.i = body->target_z;
                    if (create_ring_object_group(
                            body->target_x,
                            body->target_y,
                            body->target_z + TRAIL_RING_DROP,
                            0)) {
                        for (iter = 3; iter >= 2; iter--) {
                            create_ring_object_group(
                                body->target_x,
                                body->target_y,
                                body->target_z + TRAIL_RING_DROP,
                                iter);
                        }
                        body->steps = TRAIL_HEAD_FADE_STEPS;
                        body->phase++;
                    }
                }
            }
            follow_segment_tip(body, position);
            return;
        }
        if (node->flags & NODE_REMOVE) {
            body->steps = TRAIL_LINK_FADE_STEPS;
            body->phase++;
        }
        node = body->node;
        target = node->position;
        position->x.v += (target->x.v - position->x.v) >> 2;
        position->y.v += (target->y.v - position->y.v) >> 2;
        position->z.v += (target->z.v - position->z.v) >> 2;

        follow_segment_tip(body, position);

        node = body->node;
        node_sprite = node->sprite;
        if (node_sprite->color.c.r < sprite->color.c.r) {
            sprite->color.c.r = node_sprite->color.c.r;
        }
        if (node_sprite->color.c.g < sprite->color.c.g) {
            sprite->color.c.g = node_sprite->color.c.g;
        }
        if (node_sprite->color.c.b < sprite->color.c.b) {
            sprite->color.c.b = node_sprite->color.c.b;
        }
        if (sprite->color.c.r < COLOR_NEUTRAL_LEVEL - (body->brightness_bias * TRAIL_LIGHT_STEP)) {
            sprite->color.word += TRAIL_RGB_STEP;
        }
        return;
    case SEGMENT_FADE:
        follow_segment_tip(body, position);
        fade = sprite->color.c.r;
        fade -= fade / body->steps;
        sprite->color.c.r = fade;
        sprite->color.c.g = fade;
        sprite->color.c.b = fade;
        body->steps--;
        if (body->steps <= 0) {
            NODE_MARK_REMOVE(body);
        }
    }
}
