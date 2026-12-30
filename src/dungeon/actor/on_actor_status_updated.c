#include "common.h"
#include "dungeon/actor.h"

/* An empty hook: does nothing with the actor. Many actor update routines call it and ignore any result. */
void on_actor_status_updated(ActorRecord *actor) {
}
