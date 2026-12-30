#include "common.h"
#include "dungeon/actor.h"
#include "dungeon/effect.h"

void update_monster_removal(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    advance_actor_removal(body, position, sprite, actor);
}
