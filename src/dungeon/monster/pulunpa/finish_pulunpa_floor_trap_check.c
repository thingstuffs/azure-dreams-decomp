#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "common.h"
#include "dungeon/actor/state.h"
#include "dungeon/monster/pulunpa.h"
#include "dungeon/actor.h"
#include "dungeon/level.h"

/* Once the floor trap is resolved, resume alternate Pulunpa behaviour if marked, otherwise the ordinary dispatcher. */
void update_pulunpa_floor_trap(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor) {
    ActorActionHandler selected_action;

    if (resolve_actor_floor_trap_once(body, position, sprite, actor) > TRAP_RESULT_PENDING) {
        if (body->action_data.pulunpa.alternate_variant != 0) {
            selected_action = update_pulunpa_turn;
        } else {
            selected_action = dispatch_monster_actions_without_special;
        }
        body->action_callback.handler = selected_action;
    }
}
