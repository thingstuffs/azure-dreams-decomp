#include "common.h"
#include "dungeon/monster/ghosh/entries.h"
#include "dungeon/actor.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor/position.h"
#include "dungeon/monster/ghosh.h"

/* When the step ends, advances status timers; if the floor trap check is positive, returns to the main action
 * handler and zeroes the height offset. */
void walk_actor_to_tile_without_mp_cost(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                        ActorRecord *actor) {
    if (update_actor_movement_to_tile(body, position, sprite, actor) != 0) {
        advance_status_timers(actor);
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = update_main_actor_action_and_facing;
            body->height_offset.value = 0;
        }
    }
}
