#include "common.h"
#include "dungeon/actor.h"
#include "dungeon/actor/state.h"
#include "dungeon/level.h"

/*
 * Runs resolve_actor_floor_trap_once and installs update_actor_facing_animation when it returns
 * positive.
 */
void install_trap_handler_after_floor_trap_check(ActorRecord *owner, ObjectPosition *context, SpriteFrameState *source, ActorRecord *target) {
    if (resolve_actor_floor_trap_once(owner, context, source, target) > 0) {
        owner->unk_8C.handler = update_actor_facing_animation;
    }
}
