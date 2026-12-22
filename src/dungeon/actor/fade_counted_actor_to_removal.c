#include "common.h"
#include "dungeon/system.h"
#include "dungeon/actor.h"
#include "shared/sprite_frame_state.h"


/*
 * Advances removal fading and decrements the bounded counter on completion; otherwise clears the
 * halfword at offset 0x12.
 */
void fade_counted_actor_to_removal(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (fade_actor_to_removal(body, position, sprite, actor) != 0) {
        decrement_bounded_counter();
        return;
    }

    sprite->clut = 0;
}
