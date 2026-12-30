#include "common.h"
#include "dungeon/actor.h"
#include "dungeon/actor/state.h"
#include "dungeon/level.h"

/* Runs resolve_actor_floor_trap_once; when the trap is resolved, update_frog_turn takes over. The further
 * place of this source ends Frog's fall: there check_grounded_and_enable_hover is asked instead of the trap. */
void update_frog_floor_trap(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (resolve_actor_floor_trap_once(body, position, sprite, actor) > TRAP_RESULT_PENDING) {
        body->action_callback.handler = update_frog_turn;
    }
}
