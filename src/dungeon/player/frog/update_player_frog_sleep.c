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

/* Runs the player's sleep: lets the other actors take their turns until the sleep status ends, then gives control
 * back. */
void update_player_frog_sleep(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite,
                              ActorRecord *actor) {
    s32 state;
        /* Each test result goes through a local to match the original. */
    s32 circle_held;
    s32 fast_turn_allowed;
    GameWork *work;
        /* actor is passed on through the local sleeping_actor to match the original. */
    ActorRecord *sleeping_actor;

    state = body->action_phase;
    work = &g_game_work;
    switch (state) {
    case PLAYER_SLEEP_BEGIN:
        body->action_callback.player_handler = handle_sleeping_frog_input;
        body->action_phase += 1;
        break;
    case PLAYER_SLEEP_WAIT:
                /* sleeping_actor is set from actor in two places on purpose; this is needed to match the original. */
        if ((g_dungeon_status.flags & TURN_INPUT_HELD) == 0 &&
            (body->action_work.player.input_flags & PLAYER_ON_GROUND) != 0) {
            circle_held = work->controller.held & PAD_CIRCLE;
            sleeping_actor = actor;
            if (circle_held != 0) {
                fast_turn_allowed = check_fast_turn_allowed();
                sleeping_actor = actor;
                if (fast_turn_allowed != 0) {
                    (&g_dungeon_status)->flags |= TURN_FAST;
                }
            }
            if (get_entity_effect_value(&sleeping_actor->creature, STATUS_SLEEP) == 0) {
                body->action_callback.handler = NULL;
                g_dungeon_status.activity_counts.parts.pending_action_count += 1;
                body->action_phase += 1;
            } else {
                advance_party_turn_fractions(actor->creature.next_actor_header);
                advance_non_party_turn_fractions(actor->creature.next_actor_header);
                g_dungeon_status.flags |= TURN_ACTORS_DUE | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
            }
        }
        break;
    case PLAYER_SLEEP_WAKE:
        actor->creature.state_flags &= ~ACTOR_ASLEEP;
        advance_party_turn_fractions(actor->creature.next_actor_header);
        advance_non_party_turn_fractions(actor->creature.next_actor_header);
        g_dungeon_status.flags |= TURN_ACTORS_DUE | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
        body->action_callback.player_handler = update_actor_commands_and_facing;
        g_dungeon_status.activity_counts.parts.pending_action_count -= 1;
        break;
    }
    body->action_timer += 1;
}
