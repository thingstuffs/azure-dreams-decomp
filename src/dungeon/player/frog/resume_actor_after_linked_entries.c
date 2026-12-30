#include "common.h"
#include "dungeon/actor/motion.h"
#include "shared/dungeon_status.h"
#include "dungeon/level.h"
#include "dungeon/actor.h"

/* Ready the actors other than the player for the turns, party members first, mark the player as having acted and
 * give control back. */
void resume_actor_after_linked_entries(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                       ActorRecord *actor) {
    advance_party_turn_fractions(actor->creature.next_actor_header);
    advance_non_party_turn_fractions(actor->creature.next_actor_header);
    g_dungeon_status.flags |= TURN_ACTORS_DUE | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
    body->action_callback.player_handler = update_actor_commands_and_facing;
}
