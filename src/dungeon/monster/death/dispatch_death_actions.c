/* Death follows queued moves or checks its status and chooses an attack, a spell or a move. */
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/item.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/actor/state.h"
#include "dungeon.h"
#include "dungeon/level.h"
#include "dungeon/monster/death.h"
#include "dungeon/monster/death/death_sleep_and_mp_recovery.h"
#include "dungeon/player/object.h"
#include "dungeon/monster/hikewne.h"
#include "dungeon/monster/death_frames.h"

#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "shared/actor_action_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/room_flags.h"
#include "dungeon/monster/turn_handler.h"
#include "dungeon/monster/kewne.h"

static __inline__ void carry_out_death_action(enum TurnActionCode action,
                                              ActorRecord *body, ObjectPosition *position,
                                              SpriteFrameState *sprite, ActorRecord *actor) {
    switch (action) {
    case TURN_ACTION_ATTACK:
    case TURN_ACTION_SPECIAL:
        if (try_death_attack(body, position, sprite, actor) == MONSTER_ATTACK_REJECTED) {
            begin_death_attack(body, position, sprite, actor);
        }
        return;

    case TURN_ACTION_COMBINED_1:
    case TURN_ACTION_COMBINED_2:
    case TURN_ACTION_COMBINED_3:
        if (look_at_player_and_get_action(actor, sprite) == ACTOR_STATE_ATTACK) {
            begin_actor_spell_action(body, position, sprite,
                                     death_spell_direction_frames, update_death_turn);
            return;
        }
        /* Fall through to wait. */
    case TURN_ACTION_WAIT:
        update_actor_status_and_mp(actor);
        return;

    case TURN_ACTION_ABILITY_1:
    case TURN_ACTION_ABILITY_2:
    case TURN_ACTION_ABILITY_3:
        begin_actor_spell_action(body, position, sprite,
                                 death_spell_direction_frames, update_death_turn);
        return;

    case TURN_ACTION_MOVE:
    default:
        choose_hovering_monster_move(body, position, sprite, actor);
        return;
    }
}

static __inline__ void save_and_reset_death_motion(ActorRecord *body) {
    s32 saved_motion = body->action_data.height;

    body->action_data.halves.high = 0;
    body->tail.scratch.death.unk_B8 = 0;
    body->tail.scratch.death.velocity = 0;
    body->tail.scratch.death.acceleration = 0;
    body->tail.scratch.death.saved_motion = saved_motion;
}

static __inline__ void restore_death_idle(ActorRecord *body, SpriteFrameState *sprite,
                                          const ActorRecord *actor) {
    if (sprite->frameTable != death_direction_frames) {
        sprite->frameTable = death_direction_frames;
        select_sprite_entry(sprite, death_direction_frames[VIEW_DIRECTION(actor->creature.facing)], 1);
        sprite->frame_ticks = 1;
        save_and_reset_death_motion(body);
    }
}

/* Keep the full motion word across the change to idle or carried motion. */
void update_death_turn(ActorRecord *body, ObjectPosition *position,
                       SpriteFrameState *sprite, ActorRecord *actor) {
    if (g_dungeon_status.flags & TURN_ACTORS_MOVE) {
        follow_turn_path(body, position, sprite, actor, advance_entity_path_state);
        return;
    }

    if (actor->creature.mp == 0) {
        begin_actor_out_of_mp(body, position, sprite, actor);
        if (sprite->frameTable != death_sleep_direction_frames) {
            SELECT_VIEW_FRAMES(sprite, death_reset_direction_frames, actor->creature.facing);
        }
        return;
    }

    if (actor->creature.state_flags & ACTOR_ASLEEP) {
        if (sprite->frameTable == death_sleep_direction_frames) {
            hold_sleep(body, actor, ACTOR_REST_WAIT);
            return;
        }
        if (try_begin_actor_sleep(body, position, sprite, death_reset_direction_frames) != 0) {
            return;
        }
    }

    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE)) {
        if (actor->creature.state_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, sprite, actor);
            return;
        }

        if (body->action_id != ACTOR_STATE_NO_OP) {
            restore_death_idle(body, sprite, actor);
            body->action_id = ACTOR_STATE_NO_OP;
        }
        restore_ground_motion(body);
        actor->creature.state_flags |= ACTOR_HOVERING;

        if (actor->creature.hp_delta != 0 &&
            apply_healing_or_begin_recoil(body, position, sprite, death_hurt_direction_frames) != 0) {
            return;
        }

        if (actor->creature.state_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(body, position, sprite, actor);
            body->height_offset.w.i -= body->action_data.halves.high;
            save_and_reset_death_motion(body);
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
                carry_out_death_action(actor->creature.action_flags & ACTOR_ACTION_CODE_MASK,
                                       body, position, sprite, actor);
                return;
            }
        }
        choose_hovering_monster_move(body, position, sprite, actor);
        return;
    }

    look_at_nearby_player_when_idle(actor, sprite);
    if (!keep_current_frames(sprite)) {
        restore_death_idle(body, sprite, actor);
    }
}
