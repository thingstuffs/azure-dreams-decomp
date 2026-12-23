#include "shared/dungeon_actor_callbacks.h"
#include "dungeon/player/input.h"
#include "common.h"
#include "shared/dungeon_status.h"
#include "dungeon/level.h"
#include "shared/actor_status_flags.h"

/* Install the player controller selected by the carrying flag and return it to the caller. */
PlayerActionHandler refresh_actor_lists_and_select_controller(
    ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *actor) {
    PlayerActionHandler next_ptr;
    process_unflagged_linked_entries_alt(actor->next_actor_header);
    process_unflagged_linked_entries(actor->next_actor_header);
    g_dungeon_status.flags |= TURN_ACTORS_DUE | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
    if (actor->flags1C & ACTOR_CARRYING) {
        next_ptr = handle_carrying_player_input;
    } else {
        next_ptr = handle_player_input;
    }
    body->action_callback.player_handler = next_ptr;
    return next_ptr;
}
