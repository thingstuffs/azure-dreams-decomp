#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "common.h"
#include "dungeon/actor/state.h"
#include "dungeon/monster/pulunpa.h"
#include "dungeon/actor.h"

/* Selects an action from the variant flag when the query returns positive. */
void finish_pulunpa_floor_trap_check(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    ActorActionHandler selected_action;

    if (resolve_actor_floor_trap_once(body, position, sprite, actor) > 0) {
        if (body->action_data.bytes[3] != 0) {
            selected_action = pulunpa_variant_action_address;
        } else {
            selected_action = pulunpa_action_resume_address;
        }
        body->action_callback.handler = selected_action;
    }
}
