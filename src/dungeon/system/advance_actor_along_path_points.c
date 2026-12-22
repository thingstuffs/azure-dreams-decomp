#include "common.h"
#include "shared/dungeon_status.h"
#include "shared/dungeon_moving_views.h"
#include "shared/actor_status.h"
#include "dungeon/item.h"

   /* Advances to the next actor coordinate and updates movement state and timing. */
#include "dungeon.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"

void advance_actor_along_path_points(ActorRecord *body, s32 unused, SpriteFrameState *sprite, ActorRecord *actor)
{
    s32 step_count;
    s32 old_x;
    s32 old_y;

    if (((s8)actor->movement_queue_state) <= 0) {
        return;
    }
    if (actor->movement_queue_state <= actor->action_param) {
        return;
    }

    old_x = sprite->tile_x;
    old_y = sprite->tile_y;
    sprite->tile_x =
        actor->path_x[actor->action_param];
    sprite->tile_y =
        actor->path_y[actor->action_param];
    actor->action_param = actor->action_param + 1;

    actor->facing =
        get_rounded_facing_and_rounding_flag(old_x, old_y, sprite->tile_x,
                      sprite->tile_y, &body->action_state_flags);
    actor->flags1C |= ACTOR_REFRESH_GROUND;
    body->action_id = 0xF;
    body->action_callback.handler = 0;

    if (g_dungeon_status.flags & 0x80) {
        body->action_timer = 0;
        return;
    }

    body->action_timer = 8;
    step_count = actor->movement_queue_state;
    if (step_count > 0) {
        body->action_timer = 8 / step_count;
    }
}
