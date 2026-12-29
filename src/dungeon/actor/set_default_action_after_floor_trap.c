#include "common.h"

#include "dungeon/actor/state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/callback.h"
#include "dungeon/actor/motion.h"
#include "dungeon/level.h"

/* Resume update_actor_turn_with_hp_decay once the floor trap is resolved. */
void set_default_action_after_floor_trap(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (resolve_actor_floor_trap_once(body, position, sprite, actor) > TRAP_RESULT_PENDING) {
        body->action_callback.handler = update_actor_turn_with_hp_decay;
    }
}
