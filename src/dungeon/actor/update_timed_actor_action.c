#include "shared/actor_status_ids.h"
#include "engine/entity/effect_slots.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/system.h"
#include "dungeon/level.h"
#include "dungeon/player/action_handlers_data.h"
#include "shared/pad_state.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"

/* Waits for status slot 1 to clear, processes linked actors, and updates pending-action and dungeon flags. */
void update_timed_actor_action(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *actor) {
    s32 state;
        /* guard holds each test result in a local to match the original. */
    s32 guard;
    GameWork *work;
        /* actor is passed on through the local callResource to match the original. */
    ActorRecord *callResource;

    state = body->action_phase;
    work = &g_game_work;
    switch (state) {
    case PLAYER_SLEEP_BEGIN:
        body->action_callback.player_handler = apply_pending_actor_updates;
        body->action_phase += 1;
        break;
    case PLAYER_SLEEP_WAIT:
                /* callResource is set from actor in two places on purpose; this is needed to match the original. */
        if ((g_dungeon_status.flags & TURN_INPUT_HELD) == 0 && (body->action_work.player.input_flags & PLAYER_ON_GROUND) != 0) {
            guard = work->buttons & PAD_CIRCLE;
            callResource = actor;
            if (guard != 0) {
                guard = check_action_available_without_nearby_actor();
                callResource = actor;
                if (guard != 0) {
                    (&g_dungeon_status)->flags |= TURN_FAST;
                }
            }
            if (get_entity_effect_value(callResource, STATUS_SLEEP) == 0) {
                body->action_callback.handler = 0;
                g_dungeon_status.activity_counts.parts.pending_action_count += 1;
                body->action_phase += 1;
            } else {
                process_unflagged_linked_entries_alt(actor->next_actor_header);
                process_unflagged_linked_entries(actor->next_actor_header);
                g_dungeon_status.flags |= TURN_ACTORS_DUE | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
            }
        }
        break;
    case PLAYER_SLEEP_WAKE:
        actor->flags1C &= ~ACTOR_ASLEEP;
        process_unflagged_linked_entries_alt(actor->next_actor_header);
        process_unflagged_linked_entries(actor->next_actor_header);
        g_dungeon_status.flags |= TURN_ACTORS_DUE | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
        body->action_callback.player_handler = update_actor_commands_and_facing;
        g_dungeon_status.activity_counts.parts.pending_action_count -= 1;
        break;
    }
    body->action_timer += 1;
}
