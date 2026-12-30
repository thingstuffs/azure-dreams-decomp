#include "dungeon/monster/kewne.h"
#include "dungeon/monster/baloon_frames.h"
#include "shared/object_node.h"
#include "shared/actor_status_flags.h"
#include "dungeon/monster/baloon.h"
#include "common.h"
#include "dungeon/level/scripted_boundary.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "engine/graphics.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor/state.h"
#include "dungeon/level.h"
#include "dungeon.h"
#include "dungeon/monster/hikewne.h"
#include "dungeon/monster/troll.h"
#include "dungeon/player/object.h"

#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/room_flags.h"
#include "dungeon/monster/turn_handler.h"

static __inline__ void carry_out_baloon_action(enum TurnActionCode action,
                                               ActorRecord *body, ObjectPosition *position,
                                               SpriteFrameState *sprite, ActorRecord *actor) {
    switch (action) {
    case TURN_ACTION_ATTACK:
        if (try_baloon_attack(body, position, sprite, actor) == MONSTER_ATTACK_REJECTED) {
            begin_baloon_attack(body, position, sprite, actor);
        }
        return;

    case TURN_ACTION_SPECIAL_2:
        if (scripted_boundary_active) {
            update_actor_status_and_mp(actor);
            return;
        }
        begin_baloon_teleport(body, position, sprite, actor);
        return;

    case TURN_ACTION_SPECIAL:
        if (!(actor->creature.state_flags & ACTOR_PLAYER_AWARE)) {
            update_actor_status_and_mp(actor);
            return;
        }
        begin_baloon_carry_up(body, position, sprite, actor);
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
                                 baloon_attack_frames, update_baloon_turn_action);
        return;

    case TURN_ACTION_MOVE:
    default:
        choose_baloon_move(body, position, sprite, actor);
        return;
    }
}

/* Carrying the player up requires awareness. A scripted boundary blocks teleportation. */
void update_baloon_turn_action(ActorRecord *body, ObjectPosition *position,
                               SpriteFrameState *sprite, ActorRecord *actor) {
    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        follow_turn_path(body, position, sprite, actor, advance_baloon_along_path);
        return;
    }

    if (actor->creature.mp == 0) {
        begin_actor_out_of_mp(body, position, sprite, actor);
        if (sprite->frameTable != baloon_sleep_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, baloon_reset_direction_frames, actor->creature.facing);
        }
        return;
    }

    if (actor->creature.state_flags & ACTOR_ASLEEP) {
        if (sprite->frameTable == baloon_sleep_direction_frames) {
            hold_sleep(body, actor, ACTOR_REST_WAIT);
            return;
        }
        if (try_begin_actor_sleep(body, position, sprite, baloon_reset_direction_frames) != 0) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        if (actor->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }

        mark_idle(body);
        if (sprite->frameTable != baloon_direction_frames) {
            start_hover_idle(body, sprite, actor, baloon_direction_frames);
        }
        resume_hover(body, actor);

        if (actor->creature.hp_delta != 0 &&
            apply_healing_or_begin_recoil(
                body, position, sprite, baloon_hurt_direction_frames) != 0) {
            return;
        }

        if (actor->creature.state_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(body, position, sprite, actor);
            stop_bob_when_lifted(body);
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
                carry_out_baloon_action(actor->creature.action_flags & ACTOR_ACTION_CODE_MASK,
                                        body, position, sprite, actor);
                return;
            }
        }
        choose_baloon_move(body, position, sprite, actor);
        return;
    }

    look_at_nearby_player_when_idle(actor, sprite);
}
