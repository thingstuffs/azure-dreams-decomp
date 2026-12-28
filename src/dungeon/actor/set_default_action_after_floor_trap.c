#include "common.h"

#include "dungeon/actor/state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/callback.h"
#include "dungeon/actor/motion.h"

/* Restore the default action when the floor trap check succeeds. */
void set_default_action_after_floor_trap(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (resolve_actor_floor_trap_once(body, position, sprite, actor) > 0) {
        body->action_callback.handler = update_actor_turn_with_hp_decay;
    }
}
