#include "common.h"
#include "dungeon/system.h"
#include "dungeon/actor.h"

/*
 * Fades out and removes a defeated actor, then decrements temporary_actor_count; until it is removed, gives the
 * sprite its own CLUT at row 505.
 */
void update_volcano_rock_defeat(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor) {
    if (fade_actor_to_removal(body, position, sprite, actor) != 0) {
        decrement_bounded_counter();
        return;
    }

    sprite->clut = CLUT_ID(0, 505);
    sprite->flags |= SPRITE_OWN_CLUT;
}
