#include "common.h"
#include "dungeon/monster/golem.h"
#include "dungeon/actor.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"
#include "dungeon/actor/position.h"

/* Update the actor after a successful action and reset the entity script on a positive result. */
void finish_successful_actor_action(ActorRecord *action_entity, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    if (update_actor_movement_to_tile(action_entity, position, sprite, actor) != 0) {
        spend_actor_mp(actor, 5);
        advance_status_timers(actor);
        if (check_actor_floor_trap(sprite, actor) > 0) {
            action_entity->action_callback.handler = update_golem_actor_behavior;
            action_entity->height_offset.value = 0;
        }
    }
}
