#include "common.h"
#include "dungeon/effect.h"
#include "dungeon/actor.h"

/* Runs the actor hop-and-grow step and installs update_manoeva_item_disguise_and_fade when it completes. */
void update_manoeva_item_disguise_arrival(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                          ActorRecord *actor) {
    if (update_actor_hop_and_grow(body, position, sprite, actor)) {
        body->action_callback.handler = update_manoeva_item_disguise_and_fade;
    }
}
