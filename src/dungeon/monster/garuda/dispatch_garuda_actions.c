/* Garuda follows its path or takes its turn. Its special order tries to carry off the actor ahead. */
#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/monster/action_entries.h"
#include "dungeon/item.h"
#include "shared/object_node.h"
#include "shared/dungeon_floor.h"
#include "shared/entity.h"
#include "shared/tile_object.h"
#include "shared/sprite_frame_state.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"

#include "common.h"
#include "dungeon/actor/state.h"
#include "dungeon/actor/motion.h"
#include "dungeon.h"
#include "dungeon/actor.h"
#include "dungeon/level.h"
#include "dungeon/monster/garuda.h"
#include "dungeon/player/object.h"
#include "dungeon/modules.h"
#include "dungeon/monster/hikewne.h"
#include "dungeon/monster/garuda_frames.h"

#include "dungeon/monster/garuda/direction_frames.h"
#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/actor/callback.h"
#include "dungeon/monster/garuda/garuda_sleep_and_mp_recovery.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/room_flags.h"
#include "shared/monster_ids.h"
#include "dungeon/monster/turn_handler.h"
#include "dungeon/monster/kewne.h"

static __inline__ void abduct_or_move(ActorRecord *body, ObjectPosition *position,
                                      SpriteFrameState *sprite, ActorRecord *actor) {
    body->tail.scratch.garuda.target = probe_directional_neighbor(
        actor, sprite->tile_x, sprite->tile_y, actor->creature.facing);
    if (body->tail.scratch.garuda.target == NULL ||
        is_actor_abduct_proof(body->tail.scratch.garuda.target) ||
        body->tail.scratch.garuda.target->creature.species >= MONSTER_WALL_OF_FIRE) {
        choose_monster_move(body, position, sprite, actor);
        return;
    }
    begin_garuda_abduct(body, position, sprite, actor);
}

static __inline__ void carry_out_garuda_action(enum TurnActionCode action,
                                               ActorRecord *body, ObjectPosition *position,
                                               SpriteFrameState *sprite, ActorRecord *actor) {
    switch (action) {
    case TURN_ACTION_SPECIAL:
        abduct_or_move(body, position, sprite, actor);
        return;

    case TURN_ACTION_ATTACK:
        if (try_monster_attack(body, position, sprite, actor) == MONSTER_ATTACK_REJECTED) {
            begin_monster_attack_without_gravity(body, position, sprite, actor);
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
                                 garuda_spell_direction_frames, update_garuda_turn);
        return;

    case TURN_ACTION_MOVE:
    default:
        choose_monster_move(body, position, sprite, actor);
        return;
    }
}

/* The special order carries off the actor ahead. With nobody there, or one that cannot be carried away,
 * Garuda moves instead. */
void update_garuda_turn(ActorRecord *body, ObjectPosition *position,
                        SpriteFrameState *sprite, ActorRecord *actor) {
    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        follow_turn_path(body, position, sprite, actor, advance_monster_stored_path);
        return;
    }

    if (actor->creature.mp == 0) {
        begin_actor_out_of_mp(body, position, sprite, actor);
        if (sprite->frameTable != garuda_sleep_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, garuda_reset_direction_frames, actor->creature.facing);
        }
        return;
    }

    if (actor->creature.state_flags & ACTOR_ASLEEP) {
        if (sprite->frameTable == garuda_sleep_direction_frames) {
            hold_sleep(body, actor, ACTOR_REST_WAIT);
            return;
        }
        if (try_begin_actor_sleep(body, position, sprite,
                                  garuda_reset_direction_frames) != 0) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        if (actor->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }

        mark_idle(body);
        if (sprite->frameTable != garuda_hover_direction_frames) {
            start_hover_frames(sprite, actor, garuda_hover_direction_frames);
            body->action_data.halves.high = 0;
            body->tail.scratch.garuda.bob_phase = 0;
        }
        resume_hover(body, actor);

        if (actor->creature.hp_delta != 0 &&
            apply_healing_or_begin_recoil(
                body, position, sprite, garuda_hp_delta_direction_frames) != 0) {
            return;
        }

        if (actor->creature.state_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(body, position, sprite, actor);
            body->height_offset.w.i -= body->action_data.halves.high;
            body->action_data.halves.high = 0;
            body->tail.scratch.garuda.bob_phase = 0;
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
                carry_out_garuda_action(actor->creature.action_flags & ACTOR_ACTION_CODE_MASK,
                                        body, position, sprite, actor);
                return;
            }
        }
        choose_monster_move(body, position, sprite, actor);
        return;
    }

    look_at_nearby_player_when_idle(actor, sprite);
}
