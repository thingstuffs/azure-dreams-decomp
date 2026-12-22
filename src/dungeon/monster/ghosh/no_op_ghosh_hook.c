#include "common.h"
#include "dungeon/monster/ghosh.h"

/* This actor action leaves the current state unchanged. */
void no_op_ghosh_hook(ActorRecord *unused_body, ObjectPosition *unused_position,
                      SpriteFrameState *unused_sprite, ActorRecord *unused_actor) {
}
