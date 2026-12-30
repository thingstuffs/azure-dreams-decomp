#include "shared/dungeon_status.h"
#include "common.h"
#include "shared/entity.h"
#include "dungeon/actor.h"
#include "dungeon/actor/state_ids.h"

/* Sets the object's state to ACTOR_STATE_FLOOR_TRAP, clears its auxiliary fields, and increments the global counter. */
void begin_actor_floor_trap_action(SpriteFrameState *unused_sprite, ActorRecord *actor) {
    actor->action_id = ACTOR_STATE_FLOOR_TRAP;
    actor->action_phase = ACTOR_FLOOR_TRAP_SPRING;
    actor->action_callback.handler = NULL;
    g_dungeon_status.trap_counts.pending_trap_count++;
}
