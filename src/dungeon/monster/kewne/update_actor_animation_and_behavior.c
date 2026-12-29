#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/object_node.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "dungeon/actor.h"
#include "dungeon/monster/kewne.h"
#include "shared/actor_action_flags.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "engine/entity.h"
#include "dungeon/item.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor/state.h"
#include "dungeon.h"
#include "dungeon/level.h"
#include "dungeon/player/object.h"
#include "dungeon/monster/hikewne.h"
#include "dungeon/monster/kewne_frames.h"


#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/data.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/player/action_handlers_data.h"
#include "dungeon/level/room_flags.h"
#include "dungeon/monster/turn_handler.h"

static __inline__ void carry_out_kewne_action(enum TurnActionCode action,
                                              ActorRecord *body, ObjectPosition *position,
                                              SpriteFrameState *sprite, ActorRecord *actor) {
    switch (action) {
    case TURN_ACTION_ATTACK:
    case TURN_ACTION_SPECIAL:
        if (try_kewne_attack(body, position, sprite, actor) == KEWNE_ATTACK_NONE) {
            start_kewne_attack_action(body, position, sprite, actor);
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
                                 kewne_spell_direction_frames, dispatch_kewne_actions);
        return;

    case TURN_ACTION_MOVE:
    default:
        choose_hovering_monster_move(body, position, sprite, actor);
        return;
    }
}

/* Only player-side Kewne charges while the player holds the idle pose. */
void dispatch_kewne_actions(ActorRecord *body, ObjectPosition *position,
                                         SpriteFrameState *sprite, ActorRecord *actor) {
    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        follow_turn_path(body, position, sprite, actor, advance_actor_path_and_facing);
        return;
    }

    if (actor->creature.mp == 0) {
        begin_actor_out_of_mp(body, position, sprite, actor);
        if (sprite->frameTable != kewne_sleep_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, kewne_reset_direction_frames, actor->creature.facing);
        }
        return;
    }

    if (actor->creature.state_flags & ACTOR_ASLEEP) {
        if (sprite->frameTable == kewne_sleep_direction_frames) {
            hold_sleep(body, actor, ACTOR_REST_WAIT);
            return;
        }
        if (try_begin_actor_sleep(body, position, sprite, kewne_reset_direction_frames) != 0) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        if (actor->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }

        if (body->action_id != ACTOR_STATE_NO_OP) {
            body->action_id = ACTOR_STATE_NO_OP;
            body->tail.scratch.kewne.idle_turn_ticks = 0;
        }

        /* Let a visible turn finish before returning to idle. */
        if (sprite->frameTable == kewne_turn_frames) {
            if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
                start_hover_idle(body, sprite, actor, kewne_direction_frames);
            }
        } else if (sprite->frameTable != kewne_direction_frames) {
            start_hover_idle(body, sprite, actor, kewne_direction_frames);
        }
        resume_hover(body, actor);

        if (actor->creature.hp_delta != 0 &&
            apply_healing_or_begin_recoil(
                body, position, sprite, kewne_hurt_direction_frames) != 0) {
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
                    resolve_monster_move_choice(body, position, sprite, 0) == 0) {
                    return;
                }
                actor->creature.action_flags |= ACTOR_ACTION_AUTOMATIC;
            }
            if (action_pending(actor)) {
                carry_out_kewne_action(actor->creature.action_flags & ACTOR_ACTION_CODE_MASK,
                                       body, position, sprite, actor);
                return;
            }
        }
        choose_hovering_monster_move(body, position, sprite, actor);
        return;
    }

    if (!(actor->creature.state_flags & ACTOR_PLAYER_SIDE)) {
        look_at_nearby_player_when_idle(actor, sprite);
    } else if (get_entity_effect_value(&actor->creature, STATUS_PARALYSIS) == 0 &&
               primary_actor_record->action_id == PLAYER_STATE_IDLE_POSE) {
        try_begin_kewne_idle_turn(body, position, sprite, actor);
    }
}
