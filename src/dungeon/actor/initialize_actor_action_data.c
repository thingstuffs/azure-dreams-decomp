#include "common.h"
#include "dungeon/system.h"
#include "dungeon/actor.h"



/*
 * Advances removal fading and decrements the bounded counter on completion; otherwise sets the CLUT
 * to 0x7E40 and enables sprite flag 0x100.
 */
void initialize_actor_action_data(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (fade_actor_to_removal(body, position, sprite, actor) != 0) {
        decrement_bounded_counter();
        return;
    }

    sprite->clut = CLUT_ID(0, 505);
    sprite->flags |= SPRITE_OWN_CLUT;
}
