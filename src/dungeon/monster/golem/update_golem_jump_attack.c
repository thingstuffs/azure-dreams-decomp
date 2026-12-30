#include "dungeon/level/tile_flags.h"
#include "shared/actor_status_flags.h"
#include "shared/entity_height_offsets.h"
#include "dungeon/monster/golem.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/level.h"
#include "dungeon/player/object/set_record_integer_tile_center_api.h"
#include "dungeon/actor/ability_eligibility.h"
#include "dungeon/actor/spend_actor_mp_api.h"
#include "dungeon/system.h"
#include "dungeon/actor.h"
#include "dungeon/effect/screen.h"
#include "sdk/libgte.h"
#include "shared/actor_action_flags.h"
#include "dungeon/level/movement_limits.h"
#include "shared/direction.h"
#include "shared/audio_commands.h"

/* ActorRecord.action_phase of the attack with a jump. */
enum GolemJumpAttackPhase {
    GOLEM_JUMP_ATTACK_BEGIN = 0, /* without a target test whether the tile ahead can be entered; off screen do the damage at once and go to RETURN */
    GOLEM_JUMP_ATTACK_WIND_UP = 1, /* wait six ticks, then take off */
    GOLEM_JUMP_ATTACK_JUMP = 2, /* arc to the target; without one, to the tile ahead, or in place if that is barred */
    GOLEM_JUMP_ATTACK_STRIKE = 3, /* do the damage, then start back */
    GOLEM_JUMP_ATTACK_RETURN = 4, /* fly back, spend MP, give control back */
};

/* Frame cues during the strike of the Golem jump attack. */
enum GolemJumpFrame {
    GOLEM_JUMP_HIT_FRAME = 0xC, /* Resolve damage and create an impact effect on a hit */
    GOLEM_JUMP_RETURN_FRAME = 0x14, /* Begin the return arc and set the travel timer */
};

/* ActorRecord.tail.scratch.golem.jumps_in_place selects the jump trajectory. */
enum GolemJumpMode {
    GOLEM_JUMP_FORWARD = 0, /* Travel to the target or the next tile and reverse horizontal velocity on return */
    GOLEM_JUMP_IN_PLACE = 1, /* Jump vertically if there is no target and the next tile is unsuitable */
};

/* Golem jumps forward or, if untargeted and blocked, in place. It strikes, jumps back and pays a base cost of 2 MP. */
void update_golem_jump_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor) {
    enum {
        FIXED_TILE_SHIFT = TILE_SHIFT + 16,
        JUMP_TRAVEL_TICKS = 8
    };
    s16 terrain_height;

    switch (body->action_phase) {
    case GOLEM_JUMP_ATTACK_BEGIN: {
        s32 direction;

        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->action_phase = GOLEM_JUMP_ATTACK_RETURN;
            sprite->flags |= SPRITE_ANIM_DONE;
            resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE);
            return;
        }

        body->tail.scratch.golem.jumps_in_place = GOLEM_JUMP_FORWARD;
        if (actor->creature.target == NULL) {
            direction = FACING_DIRECTION(actor->creature.facing);
            if (is_next_tile_blocked_or_without_floor(tile_origin(sprite->tile_x), tile_origin(sprite->tile_y),
                                                      actor->creature.ground_height,
                                                      direction << DIRECTION_SHIFT) != 0 ||
                (u16)(sample_terrain_surface_height(tile_center(sprite->tile_x + dir_step_x[direction]),
                                                    tile_center(sprite->tile_y + dir_step_y[direction]),
                                                    actor->creature.ground_height - HEIGHT_STEP) -
                      actor->creature.ground_height + 63) >= 127) {
                body->tail.scratch.golem.jumps_in_place = GOLEM_JUMP_IN_PLACE;
            }
        }

        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        body->action_timer = 6;
        body->action_phase++;
    }

    /* fallthrough */
    case GOLEM_JUMP_ATTACK_WIND_UP: {
        s32 direction;

        body->action_timer--;
        if (body->action_timer != 0) {
            return;
        }

        if (body->tail.scratch.golem.jumps_in_place == GOLEM_JUMP_FORWARD) {
            direction = FACING_DIRECTION(actor->creature.facing);
            position->velocity_x.v =
                (dir_step_x[direction] << FIXED_TILE_SHIFT) / JUMP_TRAVEL_TICKS;
            position->velocity_y.v =
                (dir_step_y[direction] << FIXED_TILE_SHIFT) / JUMP_TRAVEL_TICKS;
        }
        body->action_state_flags |= ACTION_NO_GRAVITY | ACTION_NO_LANDING;
        actor->creature.state_flags &= ~ACTOR_GROUNDED;
        body->action_work.height = 0;
        body->action_timer = 16;
        body->action_phase++;
        return;
    }

    case GOLEM_JUMP_ATTACK_JUMP:
        body->height_offset.value -= body->action_work.height;
        if (body->action_timer >= 9) {
            if (actor->creature.target != NULL) {
                ObjectPosition *target_position;

                target_position = NODE_HEADER(actor->creature.target)->position;
                body->action_work.height =
                    ((target_position->z.w.i - actor->creature.ground_height) << 13) * (17 - body->action_timer) -
                    (((rsin(body->action_timer << 7) >> 4) *
                      (entity_height_offsets[actor->creature.target->creature.species] + 32))
                     << 8);
            } else if (body->tail.scratch.golem.jumps_in_place != GOLEM_JUMP_FORWARD) {

                body->action_work.height = -(((rsin(body->action_timer << 7) >> 4) * 3) << 13);
            } else {
                s32 direction;
                s32 height_offset;
                s32 arc_sample;

                direction = FACING_DIRECTION(actor->creature.facing);
                terrain_height = sample_terrain_surface_height(tile_center(sprite->tile_x + dir_step_x[direction]),
                                                               tile_center(sprite->tile_y + dir_step_y[direction]),
                                                               actor->creature.ground_height - HEIGHT_STEP);
                arc_sample = rsin(body->action_timer << 7);
                height_offset = ((terrain_height - actor->creature.ground_height) << 13) * (17 - body->action_timer);
                body->action_work.height = height_offset - (((arc_sample >> 4) * 3) << 13);
            }
        } else {
            position->velocity_x.v = position->velocity_y.v = 0;
            body->action_work.height += WORLD_UNITS(4);
        }

        body->height_offset.value += body->action_work.height;
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        play_sound_if_enabled(AUDIO_GOLEM_CHARGE);
        body->action_phase++;
        return;

    case GOLEM_JUMP_ATTACK_STRIKE: {
        s32 direction;

        if (((sprite->frame_index == GOLEM_JUMP_HIT_FRAME) &&
             (sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            if (resolve_attack_damage_and_effects(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE) !=
                NULL) {
                play_sound_if_enabled(AUDIO_MONSTER_STRIKE_3);
                create_large_animation_effect(body, position, sprite);
            }
        }

        if (((sprite->frame_index == GOLEM_JUMP_RETURN_FRAME) &&
             (sprite->flags & SPRITE_ANIM_STEPPED)) ||
            (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            if (body->tail.scratch.golem.jumps_in_place == GOLEM_JUMP_FORWARD) {
                direction = FACING_DIRECTION(actor->creature.facing);
                position->velocity_x.v =
                    -((dir_step_x[direction] << FIXED_TILE_SHIFT) / JUMP_TRAVEL_TICKS);
                position->velocity_y.v =
                    -((dir_step_y[direction] << FIXED_TILE_SHIFT) / JUMP_TRAVEL_TICKS);
            }
            body->action_timer = JUMP_TRAVEL_TICKS;
            body->action_phase++;
        }
        return;
    }

    case GOLEM_JUMP_ATTACK_RETURN:
        body->height_offset.value -= body->action_work.height;
        body->action_timer--;
        if (body->action_timer >= 0) {
            if (actor->creature.target != NULL) {
                s32 height_delta;
                s32 arc_sample;
                ObjectPosition *target_position;

                target_position = NODE_HEADER(actor->creature.target)->position;
                arc_sample = rsin(body->action_timer << 8);
                height_delta = target_position->z.w.i -
                               entity_height_offsets[actor->creature.target->creature.species] -
                               actor->creature.ground_height;
                body->action_work.height = (height_delta << 13) * body->action_timer - ((arc_sample >> 4) << 13);
            } else if (body->tail.scratch.golem.jumps_in_place != GOLEM_JUMP_FORWARD) {
                s32 arc_sample;

                arc_sample = rsin(body->action_timer << 8) >> 4;
                body->action_work.height =
                    -(body->action_timer << 19) - (arc_sample << 13);
            } else {
                s32 direction;
                s32 arc_sample;
                s32 base_height;

                direction = FACING_DIRECTION(actor->creature.facing);
                terrain_height = sample_terrain_surface_height(tile_center(sprite->tile_x + dir_step_x[direction]),
                                                               tile_center(sprite->tile_y + dir_step_y[direction]),
                                                               actor->creature.ground_height - HEIGHT_STEP);
                arc_sample = rsin(body->action_timer << 8);
                base_height = actor->creature.ground_height + 64;
                body->action_work.height = ((terrain_height - base_height) << 13) * body->action_timer -
                                           ((arc_sample >> 4) << 13);
            }
        } else {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            body->action_work.height = 0;
        }

        body->height_offset.value += body->action_work.height;
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            set_record_integer_tile_center(position, sprite->tile_x,
                                           sprite->tile_y);
            spend_actor_mp(actor, MP_POINTS(2));
            body->action_callback.handler = update_golem_turn;
            g_dungeon_status.active_actor = NULL;
            actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            body->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
            actor->creature.state_flags |= ACTOR_GROUNDED;
            advance_status_timers(actor);
        }
    }
}
