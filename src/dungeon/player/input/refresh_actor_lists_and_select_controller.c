#include "shared/dungeon_actor_callbacks.h"
#include "dungeon/player/input.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "dungeon/level.h"
#include "shared/actor_status_flags.h"

/* Install the player controller selected by the carrying flag and return it to the caller. */
PlayerActionHandler advance_turn_fractions_and_set_input_handler(
    ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *actor) {
    PlayerActionHandler next_ptr;
    advance_party_turn_fractions(actor->creature.next_actor_header);
    advance_non_party_turn_fractions(actor->creature.next_actor_header);
    g_dungeon_status.flags |= TURN_ACTORS_DUE | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
    if (actor->creature.state_flags & ACTOR_CARRYING) {
        next_ptr = handle_carrying_player_input;
    } else {
        next_ptr = handle_player_input;
    }
    body->action_callback.player_handler = next_ptr;
    return next_ptr;
}
