#include "common.h"
#include "dungeon/system.h"
#include "dungeon/actor.h"
#include "shared/sprite_frame_state.h"


/*
 * Fades out and removes a defeated actor, then decrements temporary_actor_count; until it is removed, sets the
 * sprite's CLUT to 0.
 */
void fade_counted_actor_to_removal(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (fade_actor_to_removal(body, position, sprite, actor) != 0) {
        decrement_bounded_counter();
        return;
    }

    sprite->clut = 0;
}
