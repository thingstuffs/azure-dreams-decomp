#include "common.h"

#include "dungeon/actor/state.h"
#include "dungeon/actor.h"
#include "dungeon/actor/callback.h"
#include "dungeon/actor/motion.h"
#include "dungeon/level.h"

/* Once the floor trap is resolved, the turn callback takes over: that of the volcano rock here, that of Beldo in the
 * places of its banks. */
void update_actor_floor_trap(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                             ActorRecord *actor) {
    if (resolve_actor_floor_trap_once(body, position, sprite, actor) > TRAP_RESULT_PENDING) {
        body->action_callback.handler = update_volcano_rock_turn;
    }
}
