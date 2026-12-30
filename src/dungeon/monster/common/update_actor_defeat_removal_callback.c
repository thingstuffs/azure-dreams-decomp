#include "common.h"
#include "dungeon/actor.h"

/* Call update_actor_defeat_removal and discard its completion result. */
void update_monster_defeat_second(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                  ActorRecord *actor) {
    update_actor_defeat_removal(body, position, sprite, actor);
}
