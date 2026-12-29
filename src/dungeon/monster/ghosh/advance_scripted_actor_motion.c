/* Particle count for one EMIT_GHOSH_WAKE burst. */
enum GhoshWakeSize {
    GHOSH_DRIVE_BURST_COUNT = 0x14, /* Emit a burst of spread particles as the U-Boat moves or charges */
};

#include "shared/entity.h"
#include "common.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "dungeon/monster/ghosh.h"
#include "slus.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "dungeon/system.h"
#include "engine/graphics.h"
#include "engine/texture.h"
#include "dungeon/data.h"
#include "dungeon/monster/ghosh_effect_direction_vectors_data.h"



#define EMIT_GHOSH_WAKE(actor, scripted_actor, sprite, mode) { \
    s32 index; \
    SELECT_VIEW_FRAMES(sprite, ghosh_uboat_move_direction_frames, (scripted_actor)->creature.facing); \
    play_sound_if_enabled(AUDIO_U_BOAT_WAKE); \
    for (index = 0; index < GHOSH_DRIVE_BURST_COUNT; index++) { \
        create_ghosh_spread_particle(NODE_HEADER(actor), (scripted_actor)->creature.facing, \
                                     0x8080FF, (rand() & 0xFF) | 0x80, (mode)); \
    } \
}

/* Layout of a step in the scene U-Boat path ghosh_motion_path. */
enum GhoshFlightLayout {
    GHOSH_FLIGHT_COMMAND_BYTE = 1, /* Read direction and path control from the second byte of a step */
    GHOSH_FLIGHT_STEP_BYTES = 2, /* Advance by a duration byte and a packed direction byte */
    GHOSH_FLIGHT_CONTROL_MASK = 0xF8, /* Keep the path control bits and discard the facing direction */
    GHOSH_FLIGHT_EXIT_PATH = 0xF8, /* Leave the path and start the timed departure when all control bits are set */
};

/* Runs the U-Boat's script in Ghosh's scene: it surfaces, flies a stored path, charges, tumbles back and dives, then
 * is released. */
void advance_scripted_actor_motion(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite) {
    PackedDirectionOffsets direction_vectors;
    s32 path_angle;
    s16 sprite_direction;
    SignedPair16 *start_vector;
    SignedPair16 *path_vector;
    s32 start_direction;
    s32 path_direction;
    u8 *path_step;
    u8 *path_start;
    u8 *path_table;
    ActorRecord *scripted_actor;

    direction_vectors = ghosh_effect_direction_vectors;
    scripted_actor = NODE_BODY(ghosh_scripted_actor);
    advance_sprite_animation_and_textures(sprite);
    switch (actor->action_id) {
    case GHOSH_SCENE_WAIT:
        if (actor->action_timer++ < 0x1E) {
            break;
        }
        actor->action_timer = 0;
        actor->action_id++;
        motion->velocity_x.v = WORLD_UNITS(-8);
        break;
    case GHOSH_SCENE_SLIDE_LEFT:
        motion->x.v += motion->velocity_x.v;
        if (++actor->action_timer >= 0x28) {
            actor->action_timer = 0;
            actor->action_id++;
            motion->velocity_x.v = 0;
        }
        break;
    case GHOSH_SCENE_APPEAR:
        sprite->flags &= ~SPRITE_HIDDEN;
        if (++actor->action_timer >= 0xA) {
            actor->action_timer = 0;
            actor->action_id++;
            motion->velocity_x.v = 0;
        }
        break;
    case GHOSH_SCENE_SURFACE:
        SELECT_VIEW_FRAMES(sprite, ghosh_uboat_surface_direction_frames, scripted_actor->creature.facing);
        play_sound_if_enabled(AUDIO_SURFACE);
        actor->action_timer = 0;
        actor->action_id++;
        break;
    case GHOSH_SCENE_END_SURFACE:
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            break;
        }
        actor->tail.scratch.scene_u_boat.submerged = 0;
        scripted_actor->creature.ground_height = motion->z.w.i;
        if (sprite->frameTable == ghosh_uboat_direction_frames) {
            break;
        }
        SELECT_VIEW_FRAMES(sprite, ghosh_uboat_direction_frames, scripted_actor->creature.facing);
        actor->action_timer = 0;
        actor->action_id++;
        create_directional_child_effect(actor, motion, sprite);
        break;
    case GHOSH_SCENE_RISE:
        motion->z.w.i -= 8;
        if (++actor->action_timer < 4) {
            break;
        }
        actor->action_timer = 0;
        actor->action_id++;
        motion->velocity_x.v = 0;
        actor->action_count = 0;
        actor->action_work.parts.high = 0;
        actor->height_offset.parts.high = HOVER_HEIGHT;
        break;
    case GHOSH_SCENE_SET_OFF:
        if (actor->action_timer++ < 7) {
            break;
        }
        actor->action_id++;
        SELECT_VIEW_FRAMES(sprite, ghosh_uboat_move_direction_frames, scripted_actor->creature.facing);
        motion->velocity_x.v = WORLD_UNITS(-8);
        actor->tail.scratch.scene_u_boat.path_step = 5;
        actor->action_timer = 0x10;
        path_start = ghosh_motion_path;
        path_step = path_start + actor->tail.scratch.scene_u_boat.path_step * GHOSH_FLIGHT_STEP_BYTES;
        start_direction = path_step[GHOSH_FLIGHT_COMMAND_BYTE] & DIRECTION_MASK;
        start_vector = &direction_vectors.pair[start_direction];
        motion->velocity_x.w.i = start_vector->x * 0x10;
        motion->velocity_y.w.i = start_vector->y * 0x10;
        scripted_actor->creature.facing = start_direction << DIRECTION_SHIFT;
        break;
    case GHOSH_SCENE_FLY_PATH:
        if (actor->action_timer <= 0) {
            path_table = ghosh_motion_path;
            actor->action_timer = (path_table[actor->tail.scratch.scene_u_boat.path_step * GHOSH_FLIGHT_STEP_BYTES] *
                                   4) + 1;
            path_direction = path_table[actor->tail.scratch.scene_u_boat.path_step * GHOSH_FLIGHT_STEP_BYTES +
                                        GHOSH_FLIGHT_COMMAND_BYTE] & DIRECTION_MASK;
            path_vector = &direction_vectors.pair[path_direction];
            motion->velocity_x.w.i = path_vector->x * 0x10;
            motion->velocity_y.w.i = path_vector->y * 0x10;
            path_angle = path_direction << DIRECTION_SHIFT;
            if (path_angle == scripted_actor->creature.facing) {
                motion->x.v += motion->velocity_x.v;
                motion->y.v += motion->velocity_y.v;
                actor->action_timer--;
            }
            scripted_actor->creature.facing = path_angle;
            if ((path_table[actor->tail.scratch.scene_u_boat.path_step * GHOSH_FLIGHT_STEP_BYTES +
                            GHOSH_FLIGHT_COMMAND_BYTE] & GHOSH_FLIGHT_CONTROL_MASK) == GHOSH_FLIGHT_EXIT_PATH) {
                actor->action_timer = 0x13;
                actor->action_id++;
                motion->x.v += motion->velocity_x.v;
                motion->y.v += motion->velocity_y.v;
            }
            actor->tail.scratch.scene_u_boat.path_step++;
        } else {
            motion->x.v += motion->velocity_x.v;
            motion->y.v += motion->velocity_y.v;
        }
        if (sprite->frame_index == 5) {
            EMIT_GHOSH_WAKE(actor, scripted_actor, sprite, GHOSH_SPREAD_WIDE);
            actor->action_timer--;
        } else {
            actor->action_timer--;
        }
        break;
    case GHOSH_SCENE_LEAVE_PATH:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        if (sprite->frame_index == 5) {
            EMIT_GHOSH_WAKE(actor, scripted_actor, sprite, GHOSH_SPREAD_WIDE);
        }
        if (--actor->action_timer > 0) {
            break;
        }
        actor->action_timer = 0x2E;
        actor->action_id++;
        if (sprite->frameTable == ghosh_uboat_direction_frames) {
            break;
        }
        SELECT_VIEW_FRAMES(sprite, ghosh_uboat_direction_frames, scripted_actor->creature.facing);
        break;
    case GHOSH_SCENE_LOOK_ROUND:
        if (--actor->action_timer <= 0) {
            actor->action_timer = 6;
            if (scripted_actor->creature.facing < ANGLE_HALF_TURN) {
                scripted_actor->creature.facing += ANGLE_STEP;
            } else {
                actor->action_timer = 0;
                actor->action_id++;
            }
        }
        if (actor->action_timer == 0x28) {
            scripted_actor->creature.facing = 0xE00;
        }
        if (actor->action_timer == 0x1E) {
            scripted_actor->creature.facing = 0;
        }
        if (actor->action_timer == 0x1D) {
            scripted_actor->creature.facing = ANGLE_STEP;
        }
        if (actor->action_timer == 0x12) {
            scripted_actor->creature.facing = 0;
        }
        if (actor->action_timer == 0x11) {
            scripted_actor->creature.facing = 0xE00;
        }
        if (actor->action_timer == 0xA) {
            scripted_actor->creature.facing = 0;
        }
        break;
    case GHOSH_SCENE_HOVER:
    case GHOSH_SCENE_HOVER_AGAIN:
        actor->action_work.height += rsin(actor->action_count++ * 0x55) * 0x10;
        motion->z.w.i = scripted_actor->creature.ground_height
            + actor->height_offset.parts.high - actor->action_work.parts.high;
        break;
    case GHOSH_SCENE_SET_DRIVE_FRAMES:
        if (++actor->action_timer < 3) {
            break;
        }
        actor->action_timer = 0;
        actor->action_id++;
        SELECT_VIEW_FRAMES(sprite, ghosh_uboat_move_direction_frames, scripted_actor->creature.facing);
        break;
    case GHOSH_SCENE_GET_READY:
        if (sprite->frame_index == 5) {
            EMIT_GHOSH_WAKE(actor, scripted_actor, sprite, GHOSH_SPREAD_NARROW);
        }
        if (++actor->action_timer < 0x19) {
            break;
        }
        actor->action_timer = 0;
        actor->action_id++;
        motion->velocity_x.w.i = -0x10;
        motion->velocity_y.w.i = 0;
        break;
    case GHOSH_SCENE_CHARGE:
        if (++actor->action_timer >= 0xA) {
            actor->action_timer = 0;
            actor->action_id++;
            motion->velocity_x.w.i = 4;
            motion->velocity_y.w.i = 0;
            create_offset_sprite_by_variant(motion, -0x50, 0, -0x10, GHOSH_IMPACT_DEFAULT);
            create_offset_sprite_by_variant(motion, -0x28, 0, -8, GHOSH_IMPACT_DEFAULT);
            create_offset_sprite_by_variant(motion, -0x1C, 0, -0x1E, GHOSH_IMPACT_DEFAULT);
            start_camera_shake(6, 0xC);
            play_sound_if_enabled(AUDIO_IMPACT_1);
        }
        if (actor->action_timer == 8) {
            create_offset_sprite_by_variant(motion, -0x30, 0, -0xA, GHOSH_IMPACT_RISING);
            create_offset_sprite_by_variant(motion, -0x18, 0, -0x18, GHOSH_IMPACT_RISING);
            create_offset_sprite_by_variant(motion, 0, 0, -0x10, GHOSH_IMPACT_RISING);
            start_camera_shake(6, 0xC);
            play_sound_if_enabled(AUDIO_IMPACT_1);
        }
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        if (sprite->frame_index == 5) {
            EMIT_GHOSH_WAKE(actor, scripted_actor, sprite, GHOSH_SPREAD_NARROW);
        }
        break;
    case GHOSH_SCENE_TUMBLE_BACK:
        if (++actor->action_timer < 0xE) {
            if (!(actor->action_timer & 1)) {
                scripted_actor->creature.facing += ANGLE_STEP;
                if (scripted_actor->creature.facing >= ANGLE_FULL_TURN) {
                    scripted_actor->creature.facing -= ANGLE_FULL_TURN;
                }
            }
        }
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        if (motion->z.w.i < scripted_actor->creature.ground_height) {
            motion->z.w.i += 6;
        }
        if (actor->action_timer >= 0x13) {
            actor->action_timer = 0;
            actor->action_id++;
            motion->velocity_x.w.i = motion->velocity_y.w.i = 0;
        }
        if ((actor->action_timer & 3) == 1) {
            create_random_velocity_particle(motion, -0x10, 0, -4);
            create_random_velocity_particle(motion, 0xC, 0, -0xC);
        }
        break;
    case GHOSH_SCENE_LIE:
        if (++actor->action_timer >= 0x3C) {
            actor->action_timer = 4;
            actor->action_id++;
            create_tracked_fade_sprite(actor, motion, sprite);
            SELECT_VIEW_FRAMES(sprite, ghosh_uboat_dive_direction_frames, scripted_actor->creature.facing);
            play_sound_if_enabled(AUDIO_DIVE);
        }
        if ((actor->action_timer & 3) == 1) {
            create_random_velocity_particle(motion, -0x10, 0, -4);
            create_random_velocity_particle(motion, 0xC, 0, -0xC);
        }
        break;
    case GHOSH_SCENE_DIVE:
        if (--actor->action_timer > 0) {
            break;
        }
        actor->action_id++;
        SELECT_VIEW_FRAMES(sprite, ghosh_uboat_submerged_direction_frames, scripted_actor->creature.facing);
        break;
    case GHOSH_SCENE_GONE:
        release_scripted_actor();
        break;
    default:
        break;
    }
    if (ghosh_scripted_actor == 0) {
        return;
    }
    sprite_direction = VIEW_DIRECTION(scripted_actor->creature.facing);
    if (actor->sprite_direction != sprite_direction) {
        u8 *facing_frames = sprite->frameTable;
        set_sprite_group_frame(sprite, facing_frames[sprite_direction], sprite->frame_index);
        actor->sprite_direction = sprite_direction;
    }
    if (dir_sprite_flag[sprite_direction] != 0) {
        sprite->flags |= SPRITE_FLIP_X;
    } else {
        sprite->flags &= ~SPRITE_FLIP_X;
    }
}
