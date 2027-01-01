#include "common.h"
#include "dungeon/monster/death/death_sleep_and_mp_recovery.h"
#include "dungeon/monster/death.h"
#include "dungeon/monster/death_frames.h"
#include "shared/sprite_frame_state.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "engine/texture.h"
#include "slus.h"
#include "dungeon/actor.h"
#include "dungeon/level.h"
#include "dungeon/item.h"
#include "dungeon/data.h"

struct ActorRecord;
struct ObjectPosition;
struct SpriteFrameState;
#include "dungeon/actor/lifecycle.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/movement_limits.h"

/* Runs Death state callbacks from death_callbacks, updates sprite facing and height offsets, and resolves
 * ground contact. */

static __inline__ void advance_death_position(ObjectPosition *position) {
    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
}

/* Only a change in pending turns calls for a tile check before movement. */
void update_death_motion_and_facing(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorActionHandler update_callback;
    ActorRecord *entity_base = body;
    s16 previous_updates;
    s32 offset_or_gravity_off;
    u16 height_bits;
    s16 direction;
    s16 ground_delta;
    s16 ground_height;
    s32 entity_flags;
    s32 no_gravity_or_height;
    u16 initial_flags;
    u16 sprite_flags;
    s32 height_accum;
    u16 motion_flags;

    if (g_dungeon_status.flags & TURN_ACTORS_CHOOSE) {
        ActorActionHandler entry_callback;

        entry_callback = body->action_callback.handler;
        if (entry_callback == update_death_turn) {
            entry_callback(body, position, sprite, body);
            return;
        }
        body->creature.movement_queue_state &= PATH_LENGTH_MASK;
        return;
    }

    previous_updates = body->creature.pending_turn_updates;
    if (refresh_actor_facing_and_lifecycle(body, position, sprite, body) != 0) {
        return;
    }

    update_callback = body->action_callback.handler;

    if (update_callback != NULL) {
        update_callback(body, position, sprite, body);
    }
    death_callbacks[body->action_id](body, position, sprite, body);

    if (previous_updates != body->creature.pending_turn_updates) {
        try_move_actor_to_valid_position(body, position, sprite, body);
        advance_death_position(position);
    } else {
        advance_death_position(position);
    }

    if (!(body->creature.state_flags & ACTOR_HOVERING) &&
        !(body->action_state_flags & ACTION_NO_GRAVITY)) {
        position->velocity_z.v += body->fall_ticks * FALL_SPEED_PER_TICK;
        body->fall_ticks++;
    } else {
        body->fall_ticks = 0;
    }
    body->height_offset.v += position->velocity_z.v;
    initial_flags = sprite->flags;

    if (!(initial_flags & SPRITE_OFFSCREEN)) {
        direction = VIEW_DIRECTION(entity_base->creature.facing);
        if (body->sprite_direction != direction) {
            u8 *facing_frames = sprite->frameTable;
            set_sprite_group_frame(sprite,
                                   facing_frames[direction],
                                   sprite->frame_index);
            body->sprite_direction = direction;
        }

        if (dir_sprite_flag[direction] != 0) {
            sprite->flags |= SPRITE_FLIP_X;
        } else {
            sprite->flags &= ~SPRITE_FLIP_X;
        }
        apply_actor_status_tint(entity_base->creature.state_flags, &sprite->color);
        if (!(entity_base->creature.state_flags & ACTOR_PARALYZED)) {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                advance_sprite_animation_and_textures(sprite);
            }
        } else {
            sprite->flags |= SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED;
            entity_base->creature.state_flags &= ~ACTOR_HOVERING;
        }

        entity_base->creature.state_flags &= ~ACTOR_GROUNDED;
        entity_flags = entity_base->creature.state_flags;
        if (entity_flags & ACTOR_HOVERING) {
            sprite_flags = sprite->flags;
            if (!(sprite_flags & SPRITE_UPDATED_THIS_FRAME)) {
                u8 *frame_table = sprite->frameTable;

                if (frame_table == death_direction_frames) {
                    if (sprite->frame_index == 3 && (sprite_flags & SPRITE_ANIM_STEPPED)) {
                        body->tail.scratch.death.velocity = 0x60000;
                        body->tail.scratch.death.acceleration = -0xD000;
                    }
                    body->action_data.height += body->tail.scratch.death.velocity;
                    body->tail.scratch.death.velocity += body->tail.scratch.death.acceleration;
                    if (body->action_data.height <= 0) {
                        body->action_data.height = 0;
                    }
                } else if (frame_table == death_hurt_direction_frames || frame_table == death_defeat_direction_frames) {
                    body->action_data.height -= 0x40000;
                    if (body->action_data.height <= 0) {
                        body->action_data.height = 0;
                    }
                } else if (frame_table != death_leap_launch_direction_frames &&
                           frame_table != death_leap_land_direction_frames &&
                           frame_table != death_leap_recover_direction_frames) {
                    body->action_data.height = 0;
                }
            }

            no_gravity_or_height = body->action_state_flags & ACTION_NO_GRAVITY;
            if (no_gravity_or_height == 0) {
                /* no_gravity_or_height is 0 here: the no-gravity bit is clear. */
                offset_or_gravity_off = body->height_offset.w.i;
                height_bits = body->height_offset.w.i;
                if (offset_or_gravity_off > no_gravity_or_height) {
                    body->height_offset.w.i = height_bits - HOVER_STEP;
                } else if (offset_or_gravity_off < -HOVER_BAND) {
                    body->height_offset.w.i = height_bits + HOVER_STEP;
                }
            }
        } else {
            no_gravity_or_height = body->action_data.height;
            height_accum = body->height_offset.v;
            motion_flags = body->action_state_flags;
            body->tail.scratch.death.unk_B8 = 0;
            body->action_data.height = 0;
            height_accum += no_gravity_or_height;
            body->height_offset.v = height_accum;
            offset_or_gravity_off = motion_flags & ACTION_NO_GRAVITY;
            if (offset_or_gravity_off == 0) {
                ground_delta = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                             entity_base->creature.ground_height - HEIGHT_STEP) -
                               entity_base->creature.ground_height;
                if (ground_delta < body->height_offset.w.i) {
                    body->height_offset.w.i = ground_delta;
                    body->fall_ticks = 0;
                    position->velocity_z.v = 0;
                    entity_base->creature.state_flags |= ACTOR_GROUNDED;
                }
            }
        }
    } else {
        if (initial_flags & SPRITE_ANIM_PAUSED) {
            sprite->flags = initial_flags & (~(SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED));
        } else {
            sprite->flags = initial_flags | (SPRITE_ANIM_DONE | SPRITE_ANIM_STEPPED);
        }
        entity_base->creature.state_flags &= ~ACTOR_GROUNDED;
        entity_flags = entity_base->creature.state_flags;

        if (!(entity_flags & ACTOR_HOVERING)) {
            no_gravity_or_height = body->action_data.height;
            height_accum = body->height_offset.v;
            motion_flags = body->action_state_flags;
            body->tail.scratch.death.unk_B8 = 0;
            body->action_data.height = 0;
            height_accum -= no_gravity_or_height;
            body->height_offset.v = height_accum;
            offset_or_gravity_off = motion_flags & ACTION_NO_GRAVITY;
            if (offset_or_gravity_off == 0) {
                ground_delta = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                             entity_base->creature.ground_height - HEIGHT_STEP) -
                               entity_base->creature.ground_height;
                if (ground_delta < body->height_offset.w.i) {
                    body->height_offset.w.i = ground_delta;
                    body->fall_ticks = 0;
                    position->velocity_z.v = 0;
                    entity_base->creature.state_flags |= ACTOR_GROUNDED;
                }
            }
        } else {
            if (!(sprite->flags & SPRITE_UPDATED_THIS_FRAME)) {
                u8 *frame_table = sprite->frameTable;

                if (frame_table == death_direction_frames) {
                    body->tail.scratch.death.velocity = 0;
                    body->action_data.height = 0;
                } else if (frame_table == death_hurt_direction_frames || frame_table == death_defeat_direction_frames) {
                    body->action_data.height -= 0x40000;
                    if (body->action_data.height <= 0) {
                        body->action_data.height = 0;
                    }
                } else if (frame_table != death_leap_launch_direction_frames &&
                           frame_table != death_leap_land_direction_frames &&
                           frame_table != death_leap_recover_direction_frames) {
                    body->action_data.height = 0;
                }
            }

            no_gravity_or_height = body->action_state_flags & ACTION_NO_GRAVITY;
            if (no_gravity_or_height == 0) {
                /* no_gravity_or_height is 0 here: the no-gravity bit is clear. */
                if (body->height_offset.w.i > no_gravity_or_height) {
                    body->height_offset.w.i -= HOVER_STEP;
                } else if (body->height_offset.w.i < -HOVER_BAND) {
                    body->height_offset.w.i += HOVER_STEP;
                }
            }
        }
    }
    entity_flags = entity_base->creature.state_flags;
    if (entity_flags & ACTOR_REFRESH_GROUND) {
        entity_base->creature.state_flags = entity_flags & ~ACTOR_REFRESH_GROUND;
        ground_height = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                                                      entity_base->creature.ground_height - HEIGHT_STEP);
        if (ground_height < TERRAIN_NO_FLOOR) {
            body->height_offset.w.i += entity_base->creature.ground_height - ground_height;
            entity_base->creature.ground_height = ground_height;
        }
    }
    position->z.w.i = entity_base->creature.ground_height +
                      body->height_offset.w.i -
                      body->action_data.halves.high;
    sprite->flags |= SPRITE_UPDATED_THIS_FRAME;
}
