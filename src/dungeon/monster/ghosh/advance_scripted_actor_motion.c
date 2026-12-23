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



/* Updates Beldo's scripted movement, idle animation, and particle effects. */
/* Runs Beldo's stored flight path, timed turns and particle bursts, then releases the secondary overlay
 * object. */
void advance_scripted_actor_motion(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite) {

    PackedDirectionOffsets direction_vectors;
    s32 path_angle;
    s32 final_direction;
    s16 sprite_direction;
    SignedPair16 *start_vector;
    SignedPair16 *path_vector;
    s32 start_direction;
    s32 velocity_x;
    s32 velocity_y;
    s32 path_direction;
    s32 count;
    u8 *path_step;
    u8 *path_start;
    u8 *path_table;
    ActorRecord *scripted_actor;

    direction_vectors = ghosh_effect_direction_vectors;
    scripted_actor = NODE_BODY(ghosh_scripted_actor);
    advance_sprite_animation_and_textures(sprite);
    switch (actor->action_id) {
    case 0:
        if (actor->action_timer++ < 0x1E) {
            break;
        }
        actor->action_timer = 0;
        actor->action_id++;
        motion->velocity_x.v = -0x80000;
        break;
    case 1:
        motion->x.v += motion->velocity_x.v;
        if (++actor->action_timer >= 0x28) {
            actor->action_timer = 0;
            actor->action_id++;
            motion->velocity_x.v = 0;
        }
        break;
    case 3:
        sprite->flags &= ~SPRITE_HIDDEN;
        if (++actor->action_timer >= 0xA) {
            actor->action_timer = 0;
            actor->action_id++;
            motion->velocity_x.v = 0;
        }
        break;
    case 5:
        sprite->frameTable = ghosh_frame_set_5;
        select_sprite_entry(sprite, ghosh_frame_set_5[VIEW_DIRECTION(scripted_actor->facing)], 0);
        play_sound_if_enabled(0x801);
        actor->action_timer = 0;
        actor->action_id++;
        break;
    case 6:
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            break;
        }
        actor->tail.scratch.ghosh.progress.parts.unk_B6 = 0;
        scripted_actor->ground_height = motion->z.w.i;
        if (sprite->frameTable == ghosh_frame_set_6) {
            break;
        }
        sprite->frameTable = ghosh_frame_set_6;
        select_sprite_entry(sprite, ghosh_frame_set_6[VIEW_DIRECTION(scripted_actor->facing)], 0);
        actor->action_timer = 0;
        actor->action_id++;
        create_directional_child_effect(actor, motion, sprite);
        break;
    case 7:
        motion->z.w.i -= 8;
        if (++actor->action_timer < 4) {
            break;
        }
        actor->action_timer = 0;
        actor->action_id++;
        motion->velocity_x.v = 0;
        actor->action_count = 0;
        actor->action_work.parts.high = 0;
        actor->height_offset.parts.high = -0x20;
        break;
    case 9:
        if (actor->action_timer++ < 7) {
            break;
        }
        actor->action_id++;
        sprite->frameTable = ghosh_frame_set_2;
        select_sprite_entry(sprite, ghosh_frame_set_2[VIEW_DIRECTION(scripted_actor->facing)], 0);
        motion->velocity_x.v = -0x80000;
        actor->tail.scratch.ghosh.progress.halves.low = 5;
        actor->action_timer = 0x10;
        path_start = ghosh_motion_path;
        path_step = path_start + actor->tail.scratch.ghosh.progress.halves.low * 2;
        start_direction = path_step[1] & 7;
        start_vector = &direction_vectors.pair[start_direction];
        motion->velocity_x.w.i = start_vector->x * 0x10;
        motion->velocity_y.w.i = start_vector->y * 0x10;
        scripted_actor->facing = start_direction << 9;
        break;
    case 10:
        if (actor->action_timer <= 0) {
            path_table = ghosh_motion_path;
            actor->action_timer = (path_table[actor->tail.scratch.ghosh.progress.halves.low * 2] * 4) + 1;
            path_direction = path_table[actor->tail.scratch.ghosh.progress.halves.low * 2 + 1] & 7;
            path_vector = &direction_vectors.pair[path_direction];
            motion->velocity_x.w.i = path_vector->x * 0x10;
            motion->velocity_y.w.i = path_vector->y * 0x10;
            path_angle = path_direction << 9;
            if (path_angle == scripted_actor->facing) {
                motion->x.v += motion->velocity_x.v;
                motion->y.v += motion->velocity_y.v;
                actor->action_timer--;
            }
            scripted_actor->facing = path_angle;
            if ((path_table[actor->tail.scratch.ghosh.progress.halves.low * 2 + 1] & 0xF8) == 0xF8) {
                actor->action_timer = 0x13;
                actor->action_id++;
                motion->x.v += motion->velocity_x.v;
                motion->y.v += motion->velocity_y.v;
            }
            actor->tail.scratch.ghosh.progress.halves.low++;
        } else {
            motion->x.v += motion->velocity_x.v;
            motion->y.v += motion->velocity_y.v;
        }
        if (sprite->frame_index == 5) {
            sprite->frameTable = ghosh_frame_set_2;
            select_sprite_entry(sprite, ghosh_frame_set_2[VIEW_DIRECTION(scripted_actor->facing)], 0);
            play_sound_if_enabled(0x706);
            for (count = 0; count < 0x14; count++) {
                create_ghosh_spread_particle(NODE_HEADER(actor), scripted_actor->facing, 0x8080FF, (rand() & 0xFF) | 0x80, 0);
            }
            actor->action_timer--;
        } else {
            actor->action_timer--;
        }
        break;
    case 11:
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        if (sprite->frame_index == 5) {
            sprite->frameTable = ghosh_frame_set_2;
            select_sprite_entry(sprite, ghosh_frame_set_2[VIEW_DIRECTION(scripted_actor->facing)], 0);
            play_sound_if_enabled(0x706);
            for (count = 0; count < 0x14; count++) {
                create_ghosh_spread_particle(NODE_HEADER(actor), scripted_actor->facing, 0x8080FF, (rand() & 0xFF) | 0x80, 0);
            }
        }
        if (--actor->action_timer > 0) {
            break;
        }
        actor->action_timer = 0x2E;
        actor->action_id++;
        if (sprite->frameTable == ghosh_frame_set_6) {
            break;
        }
        sprite->frameTable = ghosh_frame_set_6;
        select_sprite_entry(sprite, ghosh_frame_set_6[VIEW_DIRECTION(scripted_actor->facing)], 0);
        break;
    case 12:
        if (--actor->action_timer <= 0) {
            actor->action_timer = 6;
            if (scripted_actor->facing < 0x800) {
                scripted_actor->facing += ANGLE_STEP;
            } else {
                actor->action_timer = 0;
                actor->action_id++;
            }
        }
        if (actor->action_timer == 0x28) {
            scripted_actor->facing = 0xE00;
        }
        if (actor->action_timer == 0x1E) {
            scripted_actor->facing = 0;
        }
        if (actor->action_timer == 0x1D) {
            scripted_actor->facing = 0x200;
        }
        if (actor->action_timer == 0x12) {
            scripted_actor->facing = 0;
        }
        if (actor->action_timer == 0x11) {
            scripted_actor->facing = 0xE00;
        }
        if (actor->action_timer == 0xA) {
            scripted_actor->facing = 0;
        }
        break;
    case 8:
    case 13:
        actor->action_work.height += rsin(actor->action_count++ * 0x55) * 0x10;
        motion->z.w.i = scripted_actor->ground_height
            + actor->height_offset.parts.high - actor->action_work.parts.high;
        break;
    case 14:
        if (++actor->action_timer < 3) {
            break;
        }
        actor->action_timer = 0;
        actor->action_id++;
        sprite->frameTable = ghosh_frame_set_2;
        select_sprite_entry(sprite, ghosh_frame_set_2[VIEW_DIRECTION(scripted_actor->facing)], 0);
        break;
    case 15:
        if (sprite->frame_index == 5) {
            sprite->frameTable = ghosh_frame_set_2;
            select_sprite_entry(sprite, ghosh_frame_set_2[VIEW_DIRECTION(scripted_actor->facing)], 0);
            play_sound_if_enabled(0x706);
            for (count = 0; count < 0x14; count++) {
                create_ghosh_spread_particle(NODE_HEADER(actor), scripted_actor->facing, 0x8080FF, (rand() & 0xFF) | 0x80, 1);
            }
        }
        if (++actor->action_timer < 0x19) {
            break;
        }
        actor->action_timer = 0;
        actor->action_id++;
        motion->velocity_x.w.i = -0x10;
        motion->velocity_y.w.i = 0;
        break;
    case 16:
        if (++actor->action_timer >= 0xA) {
            actor->action_timer = 0;
            actor->action_id++;
            motion->velocity_x.w.i = 4;
            motion->velocity_y.w.i = 0;
            create_offset_sprite_by_variant(motion, -0x50, 0, -0x10, 0);
            create_offset_sprite_by_variant(motion, -0x28, 0, -8, 0);
            create_offset_sprite_by_variant(motion, -0x1C, 0, -0x1E, 0);
            initialize_timed_motion_step(6, 0xC);
            play_sound_if_enabled(0x601);
        }
        if (actor->action_timer == 8) {
            create_offset_sprite_by_variant(motion, -0x30, 0, -0xA, 1);
            create_offset_sprite_by_variant(motion, -0x18, 0, -0x18, 1);
            create_offset_sprite_by_variant(motion, 0, 0, -0x10, 1);
            initialize_timed_motion_step(6, 0xC);
            play_sound_if_enabled(0x601);
        }
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        if (sprite->frame_index == 5) {
            sprite->frameTable = ghosh_frame_set_2;
            select_sprite_entry(sprite, ghosh_frame_set_2[VIEW_DIRECTION(scripted_actor->facing)], 0);
            play_sound_if_enabled(0x706);
            for (count = 0; count < 0x14; count++) {
                create_ghosh_spread_particle(NODE_HEADER(actor), scripted_actor->facing, 0x8080FF, (rand() & 0xFF) | 0x80, 1);
            }
        }
        break;
    case 17:
        if (++actor->action_timer < 0xE) {
            if (!(actor->action_timer & 1)) {
                scripted_actor->facing += ANGLE_STEP;
                if (scripted_actor->facing >= ANGLE_FULL_TURN) {
                    scripted_actor->facing -= ANGLE_FULL_TURN;
                }
            }
        }
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        if (motion->z.w.i < scripted_actor->ground_height) {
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
    case 18:
        if (++actor->action_timer >= 0x3C) {
            actor->action_timer = 4;
            actor->action_id++;
            create_tracked_fade_sprite(actor, motion, sprite);
            sprite->frameTable = ghosh_frame_set_11;
            select_sprite_entry(sprite, ghosh_frame_set_11[VIEW_DIRECTION(scripted_actor->facing)], 0);
            play_sound_if_enabled(0x800);
        }
        if ((actor->action_timer & 3) == 1) {
            create_random_velocity_particle(motion, -0x10, 0, -4);
            create_random_velocity_particle(motion, 0xC, 0, -0xC);
        }
        break;
    case 19:
        if (--actor->action_timer > 0) {
            break;
        }
        actor->action_id++;
        sprite->frameTable = ghosh_frame_set_1;
        select_sprite_entry(sprite, ghosh_frame_set_1[VIEW_DIRECTION(scripted_actor->facing)], 0);
        break;
    case 20:
        release_scripted_ghosh_actor();
        break;
    default:
        break;
    }
    if (ghosh_scripted_actor == 0) {
        return;
    }
    final_direction = VIEW_DIRECTION(scripted_actor->facing);
    sprite_direction = final_direction;
    if (actor->sprite_direction != sprite_direction) {
        u8 *facing_frames = sprite->frameTable;
        select_indirect_table_entry(sprite, facing_frames[sprite_direction], sprite->frame_index);
        actor->sprite_direction = sprite_direction;
    }
    if (dir_sprite_flag[sprite_direction] != 0) {
        sprite->flags |= SPRITE_FLIP_X;
    } else {
        sprite->flags &= ~SPRITE_FLIP_X;
    }
}
