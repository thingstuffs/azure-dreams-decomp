/* Choose Cyclone's turn and start the selected move, attack or spell. */
#include "dungeon/monster/kewne.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/object_node.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon.h"
#include "dungeon/level.h"
#include "dungeon/player/object.h"
#include "dungeon/monster/hikewne.h"
#include "dungeon/monster/nyuel.h"

#include "dungeon/item/find_active_rect_containing_point_api.h"

#include "dungeon/monster/cyclone_frames.h"
#include "dungeon/monster/cyclone.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor/state.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/room_flags.h"
#include "dungeon/monster/path_choice.h"
#include "dungeon/monster/turn_handler.h"

/* Roll a confused turn at most once. If the search is busy or already started the spell, return.
 * Otherwise start the gesture for the target, a blocked path or a miss. */
static __inline__ void use_cyclone_special(ActorRecord *body, ObjectPosition *position,
                                           SpriteFrameState *sprite, ActorRecord *actor) {
    if (actor->creature.state_flags & ACTOR_CONFUSED) {
        roll_confused_turn(actor);
    }

    switch (try_begin_cyclone_appetite_change_ahead(body, position, sprite, actor)) {
    case -1: /* Busy */
    case 1:  /* Started by the search */
        return;
    case 0:
        begin_cyclone_appetite_change(body, position, sprite, actor);
        return;
    case 2:
        begin_cyclone_appetite_change_blocked(body, position, sprite, actor);
        return;
    case 3:
        begin_cyclone_appetite_change_missed(body, position, sprite, actor);
        return;
    }
}

static __inline__ void carry_out_cyclone_action(enum TurnActionCode action,
                                                ActorRecord *body, ObjectPosition *position,
                                                SpriteFrameState *sprite, ActorRecord *actor) {
    switch (action) {
    case TURN_ACTION_ATTACK:
        if (try_begin_monster_front_attack(body, position, sprite, actor) == MONSTER_ATTACK_REJECTED) {
            begin_cyclone_attack(body, position, sprite, actor);
        }
        return;

    case TURN_ACTION_SPECIAL:
        use_cyclone_special(body, position, sprite, actor);
        return;

    case TURN_ACTION_WAIT:
        update_actor_status_and_mp(actor);
        return;

    case TURN_ACTION_COMBINED_1:
    case TURN_ACTION_COMBINED_2:
    case TURN_ACTION_COMBINED_3:
        if (look_at_player_and_get_action(actor, sprite) != ACTOR_STATE_ATTACK) {
            update_actor_status_and_mp(actor);
            return;
        }
        /* Fall through to cast. */
    case TURN_ACTION_ABILITY_1:
    case TURN_ACTION_ABILITY_2:
    case TURN_ACTION_ABILITY_3:
        begin_actor_spell_action(body, position, sprite,
                                 cyclone_move_direction_frames, update_cyclone_turn);
        return;

    case TURN_ACTION_MOVE:
    default:
        choose_cyclone_move(body, position, sprite, actor);
        return;
    }
}

/* Paralysis suspends hovering. The special follows the result of a search ahead. */
void update_cyclone_turn(ActorRecord *body, ObjectPosition *position,
                         SpriteFrameState *sprite, ActorRecord *actor) {
    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        follow_turn_path(body, position, sprite, actor, advance_path_motion);
        return;
    }

    if (actor->creature.mp == 0) {
        begin_actor_out_of_mp(body, position, sprite, actor);
        if (sprite->frameTable != cyclone_sleep_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, cyclone_wait_direction_frames, actor->creature.facing);
        }
        return;
    }

    if (actor->creature.state_flags & ACTOR_ASLEEP) {
        if (sprite->frameTable == cyclone_sleep_direction_frames) {
            hold_sleep(body, actor, ACTOR_REST_WAIT);
            return;
        }
        if (try_begin_actor_sleep(body, position, sprite, cyclone_wait_direction_frames) != 0) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        if (actor->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }

        mark_idle(body);
        if (sprite->frameTable != cyclone_move_direction_frames) {
            start_hover_frames(sprite, actor, cyclone_move_direction_frames);
            body->action_data.halves.high = 0;
            body->tail.scratch.cyclone.correction_count = 0;
        }
        if (actor->creature.state_flags & ACTOR_PARALYZED) {
            actor->creature.state_flags &= ~ACTOR_HOVERING;
            body->action_state_flags |= ACTION_NO_GRAVITY;
        } else {
            resume_hover(body, actor);
        }

        if (actor->creature.hp_delta != 0 &&
            apply_healing_or_begin_recoil(
                body, position, sprite, cyclone_hurt_direction_frames) != 0) {
            return;
        }

        if (actor->creature.state_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(body, position, sprite, actor);
            body->height_offset.w.i -= body->action_data.halves.high;
            body->action_data.halves.high = 0;
            body->tail.scratch.cyclone.correction_count = 0;
            update_carried_monster(body, position, sprite, actor);
            return;
        }

        level_up_and_check_replacement(body, position, sprite, actor);
    }

    if (update_room_and_check_turn(sprite, actor)) {
        if (actor->creature.state_flags & ACTOR_PARALYZED) {
            update_actor_status_and_mp(actor);
            return;
        }
        if (!on_player_tile(sprite)) {
            if (!action_pending(actor)) {
                if (defer_turn_choice(actor) ||
                    resolve_monster_turn_choice(body, position, sprite, 0) == 0) {
                    return;
                }
                actor->creature.action_flags |= ACTOR_ACTION_AUTOMATIC;
            }
            if (action_pending(actor)) {
                carry_out_cyclone_action(actor->creature.action_flags & ACTOR_ACTION_CODE_MASK,
                                         body, position, sprite, actor);
                return;
            }
        }
        choose_cyclone_move(body, position, sprite, actor);
        return;
    }

    look_at_nearby_player_when_idle(actor, sprite);
}
