#include "shared/entity.h"
#include "dungeon/monster/ghosh/entries.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "dungeon/actor.h"
#include "dungeon/actor/motion.h"
#include "dungeon/monster/ghosh.h"




/* Runs the follow-up handler and assigns the shared record data when the check succeeds. */
void finish_linked_actor_motion(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_linked_actor_motion(body, position, sprite, actor) != 0) {
        check_actor_floor_trap(sprite, actor);
        body->action_callback.handler = &update_main_actor_action_and_facing;
    }
}
