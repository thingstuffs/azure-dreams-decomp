#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "engine/graphics.h"
#include "dungeon/level.h"
#include "dungeon/item.h"
#include "dungeon/monster/baloon.h"
#include "dungeon/monster/baloon_frames.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/actor/state_ids.h"

extern s32 check_movement_clearance_and_height(u32, void *, void *, s16);

/* Advance the actor along its queued path and update movement timing. */
void advance_baloon_along_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 tile_mask;
    s16 heading;
    s32 x;
    s32 y;

    if ((((s8)actor->movement_queue_state) > 0) &&
        (actor->movement_queue_state > actor->action_param)) {
        s32 next_x;
        s32 next_y;

        if (sprite->frameTable != baloon_default_frames) {
            sprite->frameTable = baloon_default_frames;
            select_sprite_entry(
                sprite,
                baloon_default_frames[VIEW_DIRECTION(actor->facing)],
                0);
            body->action_count = 0;
        }

        x = sprite->tile_x;
        y = sprite->tile_y;
        tile_mask = (actor->flags1C & ACTOR_PLAYER_SIDE) ? 0x300 : 0x3000;
        update_map_cell_flags_with_item_limit(x, y, tile_mask);

        heading = get_rounded_facing_and_rounding_flag(
            x,
            y,
            actor->path_x[actor->action_param],
            actor->path_y[actor->action_param],
            &body->action_state_flags);
        x = (s16)check_movement_clearance_and_height(heading, sprite, actor, 0x20);

        sprite->tile_x =
            actor->path_x[actor->action_param];
        tile_mask = 0x3000;
        sprite->tile_y =
            actor->path_y[actor->action_param];
        actor->action_param++;

        next_x = sprite->tile_x;
        next_y = sprite->tile_y;

        if (actor->flags1C & ACTOR_PLAYER_SIDE) {
            tile_mask = 0x300;
        }
        cycle_map_cell_flags(next_x, next_y, tile_mask);

        actor->facing = heading;
        if (x == 3 && !(g_dungeon_status.flags & 0x80) && !(sprite->flags & SPRITE_OFFSCREEN)) {
            start_baloon_facing_pose(body, position, sprite, actor);
            body->action_callback.handler = 0;
        } else {
            body->action_id = ACTOR_STATE_WALK;
            body->action_callback.handler = 0;
        }

        actor->flags1C |= ACTOR_REFRESH_GROUND;
        if (g_dungeon_status.flags & 0x80) {
            body->action_timer = 0;
            return;
        }

        body->action_timer = 8;
        x = actor->movement_queue_state;
        if (x > 0) {
            body->action_timer = 8 / x;
        }
    }

}
