#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/actor/motion.h"
#include "dungeon/player/object.h"
#include "shared/actor_status_flags.h"

/* Follows the linked position until the countdown expires, then resets and marks completion. */
s32 update_linked_actor_motion(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    ObjectPosition *linked_transform;

    if (sprite->flags & SPRITE_OFFSCREEN) {
        body->action_timer = 0;
    }
    if (body->action_timer != 0) {
        linked_transform = NODE_HEADER(actor->target)->position;
        position->velocity_x.v = linked_transform->velocity_x.v;
        position->velocity_y.v = linked_transform->velocity_y.v;
    }
    body->action_timer--;
    if (body->action_timer > 0) {
        return 0;
    }
    position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
    set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
    body->action_state_flags &= ~ACTION_NO_GRAVITY;
    actor->flags1C |= ACTOR_REFRESH_GROUND;
    g_dungeon_status.activity_counts.parts.pending_action_count -= 1;
    return 1;
}
