#include "dungeon/monster/kewne.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/object_node.h"
#include "shared/actor_status_flags.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon.h"
#include "dungeon/level.h"
#include "dungeon/player/object.h"
#include "dungeon/modules.h"
#include "dungeon/monster/hikewne.h"

#include "dungeon/monster/grineut/path_motion.h"
#include "dungeon/item/find_active_rect_containing_point_api.h"

#include "dungeon/monster/killer.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor/state.h"
#include "dungeon/monster/killer_frames.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/room_flags.h"
#include "dungeon/monster/turn_handler.h"

static __inline__ void carry_out_killer_action(enum TurnActionCode action,
                                               ActorRecord *body, ObjectPosition *position,
                                               SpriteFrameState *sprite, ActorRecord *actor) {
    switch (action) {
    case TURN_ACTION_SPECIAL:
        body->action_state_flags |= KILLER_GET_SERIOUS_CHOSEN;
        /* Fall through to the attack. */
    case TURN_ACTION_ATTACK:
        if ((actor->creature.state_flags & ACTOR_PLAYER_SIDE) &&
            (actor->creature.action_flags & ACTOR_ACTION_CODE_MASK) == TURN_ACTION_ATTACK) {
            body->action_state_flags &= ~KILLER_GET_SERIOUS_CHOSEN;
        }
        if (try_killer_attack(body, position, sprite, actor) == MONSTER_ATTACK_REJECTED) {
            begin_killer_attack_action(body, position, sprite, actor);
        }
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
                                 killer_spell_direction_frames, update_killer_behavior);
        return;

    case TURN_ACTION_MOVE:
    default:
        choose_monster_move(body, position, sprite, actor);
        return;
    }
}

/* Get Serious uses the attack path. An ordinary allied attack cancels the choice. */
void update_killer_behavior(ActorRecord *body, ObjectPosition *position,
                            SpriteFrameState *sprite, ActorRecord *actor) {
    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        follow_turn_path(body, position, sprite, actor, begin_monster_path_step_or_hop);
        return;
    }

    if (actor->creature.mp == 0) {
        begin_actor_out_of_mp(body, position, sprite, actor);
        if (sprite->frameTable != killer_sleep_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, killer_reset_direction_frames, actor->creature.facing);
        }
        return;
    }

    if (actor->creature.state_flags & ACTOR_ASLEEP) {
        if (sprite->frameTable == killer_sleep_direction_frames) {
            hold_sleep(body, actor, ACTOR_REST_WAIT);
            return;
        }
        if (try_begin_actor_sleep(body, position, sprite, killer_reset_direction_frames) != 0) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        if (actor->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }

        if (body->action_id != ACTOR_STATE_NO_OP) {
            restore_ground_idle(body, sprite, actor, killer_direction_frames);
        }
        restore_ground_motion(body);

        if (actor->creature.hp_delta != 0 &&
            apply_healing_or_begin_recoil(
                body, position, sprite, killer_hurt_direction_frames) != 0) {
            return;
        }

        if (actor->creature.state_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(body, position, sprite, actor);
            update_killer_parent_motion(body, position, sprite, actor);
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
                carry_out_killer_action(actor->creature.action_flags & ACTOR_ACTION_CODE_MASK,
                                        body, position, sprite, actor);
                return;
            }
        }
        choose_monster_move(body, position, sprite, actor);
        return;
    }

    look_at_nearby_player_when_idle(actor, sprite);
    if (!keep_current_frames(sprite)) {
        select_view_frames_if_changed(sprite, actor, killer_direction_frames);
    }
}
