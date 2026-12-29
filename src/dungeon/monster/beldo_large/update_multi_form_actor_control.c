#include "shared/actor_status_flags.h"
#include "dungeon/monster/turn_handler.h"
#include "shared/game_state.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/actor_action_flags.h"

#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"

#include "engine/graphics/select_sprite_entry_api.h"
#include "slus.h"
#include "sdk/libc.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/monster/beldo_large.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor/state.h"
#include "dungeon.h"
#include "dungeon/player/object.h"
#include "dungeon/level.h"
#include "dungeon/monster/beldo_large_frames.h"

struct ActorRecord; 
#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/level/room_flags.h"
#include "shared/action_log_codes.h"


/* In this state the actor driver keeps STATUS_SPEED active. */
enum { BELDO_SPEED_UP = 1 };

/* The rest handlers test these pose codes. The encounter script writes
 * BELDO_FORM_FIRST, BELDO_FORM_SECOND and BELDO_FORM_THIRD instead. */
enum BeldoRestPose {
    BELDO_REST_POSE_D = 0xD,
    BELDO_REST_POSE_E = 0xE,
    BELDO_REST_POSE_F = 0xF
};

/* The initial delay ranges from 15 to 46. Later delays range from 60 to 123. */
enum BeldoIdleTiming {
    BELDO_FIRST_IDLE_MIN = 15,
    BELDO_FIRST_IDLE_MASK = 0x1F,
    BELDO_IDLE_MIN = 60,
    BELDO_IDLE_MASK = 0x3F,
    BELDO_GESTURE_LAST_COUNT = 18
};

enum BeldoIdleStep {
    BELDO_IDLE_RESET,
    BELDO_IDLE_TICK
};

static __inline__ void advance_beldo_move(ActorRecord *actor, ObjectPosition *position,
                                          SpriteFrameState *sprite, ActorRecord *entity) {
    actor->action_id = ACTOR_STATE_NO_OP;
    advance_multi_form_turn_path(actor, position, sprite, entity);

    /* While speed is boosted, count every pass even if the path was empty. */
    if (actor->tail.scratch.beldo_large.state != BELDO_SPEED_UP) {
        return;
    }
    actor->tail.scratch.beldo_large.pending_actions++;
    g_dungeon_status.activity_counts.parts.pending_action_count++;
}

static __inline__ void handle_beldo_exhaustion(ActorRecord *actor, ObjectPosition *position,
                                               SpriteFrameState *sprite, ActorRecord *entity) {
    begin_actor_out_of_mp(actor, position, sprite, entity);

    /* All three cases reach the same two tables: the guard is the sleep table, the replacement the reset table. */
    switch (actor->tail.scratch.beldo_large.pose) {
    case BELDO_REST_POSE_D:
        if (sprite->frameTable == beldo_large_reset_direction_frames + 8) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, beldo_final_form_idle_variant_direction_frames + 0x68, entity->creature.facing);
        return;
    case BELDO_REST_POSE_E:
        if (sprite->frameTable == beldo_final_form_idle_variant_direction_frames + 0x70) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, beldo_large_reset_direction_frames, entity->creature.facing);
        return;
    case BELDO_REST_POSE_F:
        if (sprite->frameTable == beldo_large_sleep_direction_frames) {
            return;
        }
        SELECT_VIEW_FRAMES(sprite, beldo_initial_form_hurt_direction_frames + 0xC0, entity->creature.facing);
        return;
    }
}

static __inline__ void hold_beldo_sleep(ActorRecord *actor, ActorRecord *entity) {
    actor->action_id = ACTOR_STATE_ASLEEP;
    actor->action_phase = ACTOR_REST_WAIT;
    actor->action_callback.handler = 0;
    entity->creature.state_flags &= ~ACTOR_HOVERING;
}

static __inline__ void start_beldo_long_idle(ActorRecord *actor, SpriteFrameState *sprite,
                                             ActorRecord *entity, u8 *idle) {
    SELECT_VIEW_FRAMES(sprite, idle, entity->creature.facing);
    actor->action_count = 0;
    actor->action_work.parts.ticks = (rand() & BELDO_IDLE_MASK) + BELDO_IDLE_MIN;
}

static __inline__ void start_beldo_gesture(ActorRecord *actor, SpriteFrameState *sprite,
                                           ActorRecord *entity, u8 *gesture) {
    SELECT_VIEW_FRAMES(sprite, gesture, entity->creature.facing);
    advance_sprite_animation_and_textures(sprite);
    actor->action_count = 0;
}

/* On reset the caller sets the short delay. On later ticks the last two
 * forms alternate idle frames with a gesture. Both tests use the old count.
 * The gesture test can run on the same tick that starts it. */
static __inline__ void update_beldo_idle_frames(ActorRecord *actor, SpriteFrameState *sprite,
                                                ActorRecord *entity, enum BeldoIdleStep step) {
    switch (actor->tail.scratch.beldo_large.pose) {
    case BELDO_FORM_FIRST:
        if (sprite->frameTable != beldo_initial_form_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, beldo_initial_form_direction_frames, entity->creature.facing);
        }
        break;
    case BELDO_FORM_UNUSED:
        if (sprite->frameTable != beldo_variant_form_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, beldo_variant_form_direction_frames, entity->creature.facing);
        }
        break;

    case BELDO_FORM_SECOND:
        if (step == BELDO_IDLE_RESET) {
            if (sprite->frameTable != beldo_mid_form_direction_frames) {
                SELECT_VIEW_FRAMES(sprite, beldo_mid_form_direction_frames, entity->creature.facing);
            }
            break;
        }
        if (sprite->frameTable != beldo_mid_form_direction_frames &&
            sprite->frameTable != beldo_mid_form_idle_variant_direction_frames) {
            start_beldo_long_idle(actor, sprite, entity, beldo_mid_form_direction_frames);
        }
        if (sprite->frameTable == beldo_mid_form_direction_frames &&
            actor->action_count++ >= actor->action_work.parts.ticks) {
            start_beldo_gesture(actor, sprite, entity, beldo_mid_form_idle_variant_direction_frames);
        }
        if (sprite->frameTable == beldo_mid_form_idle_variant_direction_frames &&
            actor->action_count++ >= BELDO_GESTURE_LAST_COUNT) {
            start_beldo_long_idle(actor, sprite, entity, beldo_mid_form_direction_frames);
        }
        break;

    case BELDO_FORM_THIRD:
        if (step == BELDO_IDLE_RESET) {
            if (sprite->frameTable != beldo_final_form_direction_frames) {
                SELECT_VIEW_FRAMES(sprite, beldo_final_form_direction_frames, entity->creature.facing);
            }
            break;
        }
        if (sprite->frameTable != beldo_final_form_direction_frames &&
            sprite->frameTable != beldo_final_form_idle_variant_direction_frames) {
            start_beldo_long_idle(actor, sprite, entity, beldo_final_form_direction_frames);
        }
        if (sprite->frameTable == beldo_final_form_direction_frames &&
            actor->action_count++ >= actor->action_work.parts.ticks) {
            start_beldo_gesture(actor, sprite, entity, beldo_final_form_idle_variant_direction_frames);
        }
        if (sprite->frameTable == beldo_final_form_idle_variant_direction_frames &&
            actor->action_count++ >= BELDO_GESTURE_LAST_COUNT) {
            start_beldo_long_idle(actor, sprite, entity, beldo_final_form_direction_frames);
        }
        break;
    }
}

static __inline__ void restore_beldo_idle(ActorRecord *actor, SpriteFrameState *sprite,
                                          ActorRecord *entity) {
    if (actor->action_id != ACTOR_STATE_NO_OP) {
        update_beldo_idle_frames(actor, sprite, entity, BELDO_IDLE_RESET);
        actor->action_id = ACTOR_STATE_NO_OP;
        actor->action_count = 0;
        actor->action_work.parts.ticks = (rand() & BELDO_FIRST_IDLE_MASK) + BELDO_FIRST_IDLE_MIN;
    }
    actor->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
}

static __inline__ void tick_beldo_idle(ActorRecord *actor, SpriteFrameState *sprite,
                                       ActorRecord *entity) {
    if ((g_dungeon_status.flags & TURN_ACTORS_CHOOSE) ||
        (sprite->flags & SPRITE_UPDATED_THIS_FRAME) ||
        (entity->creature.state_flags & ACTOR_PARALYZED) ||
        (GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE)) {
        return;
    }

    update_beldo_idle_frames(actor, sprite, entity, BELDO_IDLE_TICK);
}

/* A failed attempt to join an attack can return to this controller. */
static __inline__ void begin_beldo_spell(ActorRecord *actor, ObjectPosition *position,
                                         SpriteFrameState *sprite, u8 *frames) {
    begin_actor_spell_action(actor, position, sprite, frames, update_multi_form_actor_control);
}

static __inline__ void use_beldo_ability(ActorRecord *actor, ObjectPosition *position,
                                         SpriteFrameState *sprite) {
    switch (actor->tail.scratch.beldo_large.pose) {
    case BELDO_FORM_FIRST:
        begin_beldo_spell(actor, position, sprite, beldo_initial_form_spell_direction_frames);
        return;
    case BELDO_FORM_UNUSED:
        begin_beldo_spell(actor, position, sprite, beldo_variant_form_spell_direction_frames);
        return;
    case BELDO_FORM_SECOND:
        begin_beldo_spell(actor, position, sprite, beldo_mid_form_spell_direction_frames);
        return;
    case BELDO_FORM_THIRD:
        begin_beldo_spell(actor, position, sprite, beldo_final_form_spell_direction_frames);
        return;
    }
}

static __inline__ void dispatch_beldo_action(ActorRecord *actor, ObjectPosition *position,
                                             SpriteFrameState *sprite, ActorRecord *entity) {
    switch (entity->creature.action_flags & ACTOR_ACTION_CODE_MASK) {
    case TURN_ACTION_ATTACK:
        /* A nonzero result means an attack started or the actor must wait. */
        if (try_actor_attack(actor, position, sprite, entity) == 0) {
            start_actor_attack(actor, position, sprite, entity);
        }
        return;

    case TURN_ACTION_SPECIAL:   /* Targeted ribbons */
        begin_large_beldo_targeted_ribbons(actor, position, sprite, entity);
        return;
    case TURN_ACTION_SPECIAL_2: /* Ribbon knockback */
        begin_large_beldo_ribbon_knockback(actor, position, sprite, entity);
        return;

    case TURN_ACTION_WAIT:
        update_actor_status_and_mp(entity);
        return;

    /* Face the player even if there is no attack to join. */
    case TURN_ACTION_COMBINED_1:
    case TURN_ACTION_COMBINED_2:
    case TURN_ACTION_COMBINED_3:
        if (look_at_player_and_get_action(entity, sprite) != ACTOR_STATE_ATTACK) {
            update_actor_status_and_mp(entity);
            return;
        }
        /* Fall through to the ability cases. */
    case TURN_ACTION_ABILITY_1:
    case TURN_ACTION_ABILITY_2:
    case TURN_ACTION_ABILITY_3:
        use_beldo_ability(actor, position, sprite);
        return;

    case TURN_ACTION_UNUSED:
    case TURN_ACTION_MOVE:
    default:
        advance_actor_movement_step(actor, position, sprite, entity);
        return;
    }
}

static __inline__ void take_beldo_turn(ActorRecord *actor, ObjectPosition *position,
                                       SpriteFrameState *sprite, ActorRecord *entity) {
    if (entity->creature.state_flags & ACTOR_PARALYZED) {
        update_actor_status_and_mp(entity);
        return;
    }

    /* On the player's tile, leave the turn to advance_actor_movement_step. */
    if (sprite->tile_x == reference_tile_object.tile_x &&
        sprite->tile_y == reference_tile_object.tile_y) {
        advance_actor_movement_step(actor, position, sprite, entity);
        return;
    }

    /* An existing order bypasses both the encounter script and automatic choice. */
    if (!(entity->creature.action_flags & ACTOR_ACTION_PENDING)) {
        /* Defer the choice if Beldo moves to the end of the actor ring. */
        if ((g_dungeon_status.flags & TURN_ACTORS_CHOOSE) &&
            move_actor_after_in_turn_order(
                entity, NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
            return;
        }

        if (GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE) {
            run_beldo_large_action_script(actor, position, sprite);
            entity->creature.movement_queue_state &= PATH_LENGTH_MASK;
            update_actor_status_and_mp(entity);
            entity->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
            return;
        }

        /* The chooser can handle a wait or movement on its own. */
        if (resolve_beldo_turn_choice(actor, position, sprite, 0) == 0) {
            return;
        }
        entity->creature.action_flags |= ACTOR_ACTION_AUTOMATIC;
        if (!(entity->creature.action_flags & ACTOR_ACTION_PENDING)) {
            advance_actor_movement_step(actor, position, sprite, entity);
            return;
        }
    }

    dispatch_beldo_action(actor, position, sprite, entity);
}

/* Runs movement, attacks and spells for Beldo's forms; when idle, the second and third forms also play a gesture now
 * and then. */
void update_multi_form_actor_control(ActorRecord *actor, ObjectPosition *position,
                                     SpriteFrameState *sprite, ActorRecord *entity) {
    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        advance_beldo_move(actor, position, sprite, entity);
        return;
    }

    /* Release the actions counted during the movement pass. */
    if (actor->tail.scratch.beldo_large.state == BELDO_SPEED_UP &&
        actor->tail.scratch.beldo_large.pending_actions != 0) {
        g_dungeon_status.activity_counts.parts.pending_action_count -=
            actor->tail.scratch.beldo_large.pending_actions;
        actor->tail.scratch.beldo_large.pending_actions = 0;
    }

    /* At zero MP this update ends before the sleep check, whatever the pose. */
    if (entity->creature.mp == 0) {
        handle_beldo_exhaustion(actor, position, sprite, entity);
        return;
    }

    /* Only the three rest codes try to sleep. Paralysis can cancel sleep during reset. */
    if (entity->creature.state_flags & ACTOR_ASLEEP) {
        /* BYTES: Grouping the three cases has the same effect but changes the branches. */
        switch (actor->tail.scratch.beldo_large.pose) {
        case BELDO_REST_POSE_D:
            if (sprite->frameTable == beldo_large_sleep_direction_frames) {
                hold_beldo_sleep(actor, entity);
                return;
            }
            if (try_begin_actor_sleep(actor, position, sprite, beldo_large_reset_direction_frames) != 0) {
                return;
            }
            break;
        case BELDO_REST_POSE_E:
            if (sprite->frameTable == beldo_large_sleep_direction_frames) {
                hold_beldo_sleep(actor, entity);
                return;
            }
            if (try_begin_actor_sleep(actor, position, sprite, beldo_large_reset_direction_frames) != 0) {
                return;
            }
            break;
        case BELDO_REST_POSE_F:
            if (sprite->frameTable == beldo_large_sleep_direction_frames) {
                hold_beldo_sleep(actor, entity);
                return;
            }
            if (try_begin_actor_sleep(actor, position, sprite, beldo_large_reset_direction_frames) != 0) {
                return;
            }
            break;
        }
    }

    /* Outside the choice pass a push takes priority over returning to idle. */
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        if (entity->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(actor, position, sprite, entity);
            return;
        }

        restore_beldo_idle(actor, sprite, entity);

        /* For the four forms, healing is immediate and recoil ends this update. */
        if (entity->creature.hp_delta != 0) {
            switch (actor->tail.scratch.beldo_large.pose) {
            case BELDO_FORM_FIRST:
                if (apply_healing_or_begin_recoil(
                        actor, position, sprite, beldo_initial_form_hurt_direction_frames) != 0) {
                    return;
                }
                break;
            case BELDO_FORM_UNUSED:
                if (apply_healing_or_begin_recoil(
                        actor, position, sprite, beldo_variant_form_hurt_direction_frames) != 0) {
                    return;
                }
                break;
            case BELDO_FORM_SECOND:
                if (apply_healing_or_begin_recoil(
                        actor, position, sprite, beldo_mid_form_hurt_direction_frames) != 0) {
                    return;
                }
                break;
            case BELDO_FORM_THIRD:
                if (apply_healing_or_begin_recoil(
                        actor, position, sprite, beldo_final_form_hurt_direction_frames) != 0) {
                    return;
                }
                break;
            }
        }

        if (entity->creature.state_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(actor, position, sprite, entity);
            update_multi_form_actor_movement(actor, position, sprite, entity);
            return;
        }

        /* At the level threshold, Beldo can release his slot and clear experience without leveling up. */
        if (can_entity_gain_level(entity) != 0) {
            if (g_dungeon_status.active_actor != entity ||
                g_dungeon_status.pending_display_owner != 0 ||
                (s16)g_dungeon_status.activity_counts.parts.pending_action_count >= 2 ||
                (g_dungeon_status.flags & TURN_PLAYER_STEP)) {
                return;
            }
            entity->creature.experience = 0;
            g_dungeon_status.active_actor = 0;
        }
    }

    /* Update the room even between turns. A negative index means no room. */
    sprite->room_index = find_active_room_at_tile(sprite->tile_x, sprite->tile_y);

    if (entity->creature.pending_turn_updates > 0) {
        take_beldo_turn(actor, position, sprite, entity);
        return;
    }

    /* Outside Holy Beam rooms, an enemy can turn to a neighboring player.
     * Diagonal neighbors must have matching room indices. */
    if (!(entity->creature.state_flags & ACTOR_PLAYER_SIDE) &&
        !(GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE) &&
        (sprite->room_index < 0 || !(dungeon_rooms[sprite->room_index].flags & ROOM_HOLY_BEAM)) &&
        !(entity->creature.state_flags & (ACTOR_BLIND | ACTOR_PARALYZED | ACTOR_CONFUSED)) &&
        are_tiles_adjacent_no_cross_room_diagonal(
            sprite->tile_x, sprite->tile_y,
            reference_tile_object.tile_x, reference_tile_object.tile_y) != 0) {
        look_at_player(entity, sprite);
    }

    /* Turning is allowed even when the idle animation cannot advance. */
    tick_beldo_idle(actor, sprite, entity);
}
