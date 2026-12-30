#include "dungeon/monster/kewne.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/object_node.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "engine/entity/effect_slots.h"
#include "dungeon/system/random.h"
#include "shared/tile_object.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/actor_action.h"
#include "shared/sprite_frame_state.h"
#include "dungeon.h"
#include "dungeon/level.h"
#include "dungeon/monster/picket.h"
#include "dungeon/monster/picket_movement_data.h"
#include "dungeon/system/get_tile_chebyshev_distance_api.h"

#include "dungeon/player/object/action_state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/monster/picket_frames.h"

#include "dungeon/actor/state.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/awareness.h"

/* Takes Picket through sleep: plays its sleep animations and sleeping turns, in which it may wake if the player is
 * near, then hands back to its behavior. */
void update_sleeping_picket(ActorRecord *body, ObjectPosition *position, SpriteFrameState *in_sprite,
                            ActorRecord *in_actor) {
    ActorRecord *actor = in_actor;
    DungeonGlobalStatus *dungeon_status;
    s32 actor_flags;
    u8 *wake_frames;

    switch (body->action_phase) {
    case PICKET_SLEEP_BEGIN:
        if (in_sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            u8 *anim_table;
            DungeonGlobalStatus *system_state;

            anim_table = picket_status_action_frames;
            SELECT_VIEW_FRAMES(in_sprite, anim_table, actor->creature.facing);
            system_state = &g_dungeon_status;
            system_state->activity_counts.parts.pending_action_count--;
            body->action_phase++;
            return;
        }
        return;
    case PICKET_SLEEP_WAIT:
        if (in_sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            u8 *anim_table;

            anim_table = picket_sleep_direction_frames;
            SELECT_VIEW_FRAMES(in_sprite, anim_table, actor->creature.facing);
        }

        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) == 0) {
            u8 *anim_table;

            anim_table = picket_status_action_frames;
            SELECT_VIEW_FRAMES(in_sprite, anim_table, actor->creature.facing);

            if (in_sprite->flags & SPRITE_OFFSCREEN) {
                break;
            }

            g_dungeon_status.activity_counts.parts.pending_action_count++;
            body->action_phase++;
            return;
        }

        dungeon_status = &g_dungeon_status;
        if (dungeon_status->flags & TURN_ACTORS_MOVE) {
            return;
        }

        if (actor->creature.hp_delta != 0) {
            if (apply_healing_or_begin_recoil(body, position, in_sprite, NULL) != 0) {
                return;
            }
        }

        if (actor->creature.mp == 0) {
            if (dungeon_status->flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) {
                return;
            }
            begin_actor_out_of_mp(body, position, in_sprite, actor);
            return;
        }

        if (has_pending_actor_or_turn_action(actor) != 0) {
            return;
        }

        actor_flags = actor->creature.state_flags;
        if (actor_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, in_sprite, actor);
            return;
        }

        if (actor_flags & ACTOR_LIFTED) {
            begin_carried_actor_state(body, position, in_sprite, actor);
            update_carried_monster(body, position, in_sprite, actor);
            return;
        }

        if (actor->creature.pending_turn_updates == 0) {
            return;
        }

        if (has_pending_actor_or_turn_action(actor) != 0) {
            if (move_actor_after_in_turn_order(actor,
                                               NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0) {
                return;
            }
        }

        update_actor_status_and_mp(actor);
        on_actor_status_updated(actor);

        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
            SpriteFrameState *player_sprite;
            s8 room_index;

            player_sprite = &reference_tile_object;
            room_index = in_sprite->room_index;
            if ((((room_index == player_sprite->room_index) &&
                  (room_index >= 0)) ||
                 (get_tile_chebyshev_distance(player_sprite, in_sprite) < WAKE_RANGE_TILES)) &&
                ((generate_random_value() & SLEEP_WAKE_ROLL_MASK) == 0)) {
                end_actor_status_effects(actor, STATUS_SLEEP);
            }
        }

        if (get_entity_effect_value(&actor->creature, STATUS_SLEEP) != 0) {
            return;
        }

        wake_frames = picket_status_action_frames;
        SELECT_VIEW_FRAMES(in_sprite, wake_frames, actor->creature.facing);

        if (in_sprite->flags & SPRITE_OFFSCREEN) {
            break;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count++;
        body->action_phase++;
        return;
    case PICKET_SLEEP_WAKE:
        if (in_sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            u8 *anim_table;

            anim_table = picket_reset_direction_frames;
            SELECT_VIEW_FRAMES(in_sprite, anim_table, actor->creature.facing);
            body->action_phase++;
            return;
        }
        return;
    case PICKET_SLEEP_END:
        if (!(in_sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count--;
        break;
    default:
        return;
    }

    actor->creature.state_flags &= ~ACTOR_ASLEEP;
    body->action_callback.handler = update_picket_turn;
}
