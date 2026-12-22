#include "shared/sprite_frame_state.h"
#include "shared/entity.h"
#include "common.h"
#include "shared/dungeon_floor.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor.h"
#include "dungeon/monster/u_boat.h"
#include "dungeon/player/object.h"
#include "shared/actor_status_flags.h"

/* Resets actor state and updates entity flags when global and entity checks allow it. */
void complete_actor_action(ActorRecord *actor, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *entity) {

    entity->movement_queue_state &= 0x7F;
    if (!(g_dungeon_status.flags & 0x2000) &&
        try_claim_dungeon_action_slot(entity) == 0 &&
        try_claim_dungeon_action_slot(entity) == 0) {
        actor->action_callback.handler = 0;
        actor->action_id = 0x17;
        actor->action_phase = 0;
        actor->action_timer = 0;
        actor->tail.scratch.u_boat.phase = 0;
        actor->tail.scratch.u_boat.step = 0;
        actor->tail.scratch.u_boat.substep = 0;
        entity->flags1C &= ~ACTOR_HOVERING;
        dungeon_floor_flags |= 0x40;
        actor->action_state_flags |= 8;
        advance_status_timers(entity);
        entity->pending_turn_updates -= 1;
    }
}
