#include "common.h"
#include "dungeon/actor.h"

/* Applies the actor's value delta, then caps its HP at max_hp; the first three arguments are unused. */
void apply_actor_delta_and_cap_value(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    u8 limit;

    (void)body;
    (void)position;
    (void)sprite;
    apply_clamped_actor_value_delta(actor);
    limit = actor->max_hp;
    if (limit < actor->hp) {
        actor->hp = limit;
    }
}
