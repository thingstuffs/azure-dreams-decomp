#include "common.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor.h"
#include "dungeon/effect.h"
#include "dungeon/monster/weadog.h"
#include "dungeon/player/object.h"

/* Clears an entity flag and resets its action state after processing completes. */
void finish_actor_turn_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *unused_sprite, ActorRecord *entity) {
    entity->movement_queue_state &= 0x7F;
    if (!(g_dungeon_status.flags & 0x2000) && (try_claim_dungeon_action_slot(entity) == 0)) {
        apply_camera_offset_and_select_target(NODE_HEADER(entity), position, 8, 0x300);
        if (try_claim_dungeon_action_slot(entity) == 0) {
            body->action_callback.handler = 0;
            body->action_id = WEADOG_STATE_THROW_MEAT;
            body->action_phase = 0;
            advance_status_timers(entity);
            entity->pending_turn_updates--;
            body->action_timer = 0;
        }
    }
}
