#include "common.h"
#include "dungeon/system.h"
#include "dungeon/actor.h"



/*
 * Advances removal fading and decrements the bounded counter on completion; otherwise sets the CLUT
 * to 0x7E40 and enables sprite flag 0x100.
 */
void initialize_actor_action_data(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *context) {
    if (fade_actor_to_removal(actor, position, sprite, context) != 0) {
        decrement_bounded_counter();
        return;
    }

    sprite->clut = 0x7E40;
    sprite->flags |= SPRITE_OWN_CLUT;
}
