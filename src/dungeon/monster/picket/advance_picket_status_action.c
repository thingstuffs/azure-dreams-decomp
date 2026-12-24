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


/* ActorRecord.action_phase of ACTOR_STATE_ASLEEP. */
enum PicketSleepPhase {
    PICKET_SLEEP_BEGIN = 0, /* wait for the end of the running frames */
    PICKET_SLEEP_WAIT = 1, /* wait asleep */
    PICKET_SLEEP_WAKE = 2, /* wait for the end of the first frames after the sleep */
    PICKET_SLEEP_END = 3, /* wait for the end of the next ones, then give control back */
};

/* Advances an actor's action state, updating directional animations and status transitions. */
void advance_picket_status_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *in_sprite, ActorRecord *in_actor) {
    ActorRecord *actor = in_actor;
    DungeonGlobalStatus *input_state;
    s32 actor_flags;
    u8 *anim_table_2;

    switch (body->action_phase) {
    case PICKET_SLEEP_BEGIN:
        if (in_sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            u8 *anim_table;
            DungeonGlobalStatus *system_state;

            anim_table = picket_status_action_frames;
            SELECT_VIEW_FRAMES(in_sprite, anim_table, actor->facing);
            system_state = &g_dungeon_status;
            system_state->activity_counts.parts.pending_action_count--;
            body->action_phase++;
            return;
        }
        return;
    case PICKET_SLEEP_WAIT:
        if (in_sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            u8 *anim_table;

            anim_table = picket_frame_set_6;
            SELECT_VIEW_FRAMES(in_sprite, anim_table, actor->facing);
        }

        if (get_entity_effect_value(actor, STATUS_SLEEP) == 0) {
            u8 *anim_table;

            anim_table = picket_status_action_frames;
            SELECT_VIEW_FRAMES(in_sprite, anim_table, actor->facing);

            if (in_sprite->flags & SPRITE_OFFSCREEN) {
                break;
            }

            g_dungeon_status.activity_counts.parts.pending_action_count++;
            body->action_phase++;
            return;
        }

        input_state = &g_dungeon_status;
        if (input_state->flags & TURN_ACTORS_MOVE) {
            return;
        }

        if (actor->hp_delta != 0) {
            if (begin_ready_actor_directional_action(body, position, in_sprite, 0) != 0) {
                return;
            }
        }

        if (actor->mp == 0) {
            if (input_state->flags & (TURN_ACTORS_CHOOSE | TURN_PLAYER_STEP)) {
                return;
            }
            advance_actor_pending_action(body, position, in_sprite, actor);
            return;
        }

        if (has_pending_actor_or_turn_action(actor) != 0) {
            return;
        }

        actor_flags = actor->flags1C;
        if (actor_flags & ACTOR_PUSH_PENDING) {
            begin_pushed_actor_move(body, position, in_sprite, actor);
            return;
        }

        if (actor_flags & ACTOR_LIFTED) {
            begin_actor_move_to_target_facing(body, position, in_sprite, actor);
            func_80174060(body, position, in_sprite, actor);
            return;
        }

        if (actor->pending_turn_updates == 0) {
            return;
        }

        if (has_pending_actor_or_turn_action(actor) != 0) {
            if (check_entity_relation(actor,
                    NODE_BODY(primary_actor_record->previous_actor_header)) != 0) {
                return;
            }
        }

        update_actor_status_and_mp(actor);
        on_actor_status_updated(actor);

        if (get_entity_effect_value(actor, STATUS_SLEEP) != 0) {
            SpriteFrameState *origin;
            s8 coordinate;

            origin = &reference_tile_object;
            coordinate = in_sprite->room_index;
            if ((((coordinate == origin->room_index) &&
                        (coordinate >= 0)) ||
                 (get_tile_chebyshev_distance(origin, in_sprite) < 2)) &&
                ((generate_random_value() & 7) == 0)) {
                clear_slots_of_type(actor, STATUS_SLEEP);
            }
        }

        if (get_entity_effect_value(actor, STATUS_SLEEP) != 0) {
            return;
        }

        anim_table_2 = picket_status_action_frames;
        SELECT_VIEW_FRAMES(in_sprite, anim_table_2, actor->facing);

        if (in_sprite->flags & SPRITE_OFFSCREEN) {
            break;
        }

        g_dungeon_status.activity_counts.parts.pending_action_count++;
        body->action_phase++;
        return;
    case PICKET_SLEEP_WAKE:
        if (in_sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            u8 *anim_table;

            anim_table = picket_frame_set_3;
            SELECT_VIEW_FRAMES(in_sprite, anim_table, actor->facing);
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

    actor->flags1C &= ~ACTOR_ASLEEP;
    body->action_callback.handler = update_picket_behavior;
}
