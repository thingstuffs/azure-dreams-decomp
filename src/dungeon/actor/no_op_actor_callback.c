#include "common.h"
#include "dungeon/actor/motion.h"
#include "shared/dungeon_status.h"
#include "dungeon/level.h"
#include "dungeon/actor.h"

/* Resume the player handler after both lists have processed the linked actors. */
void resume_actor_after_linked_entries(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    process_unflagged_linked_entries_alt(actor->next_actor_header);
    process_unflagged_linked_entries(actor->next_actor_header);
    g_dungeon_status.flags |= TURN_ACTORS_DUE | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
    body->action_callback.player_handler = update_actor_commands_and_facing;
}
