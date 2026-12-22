#include "shared/entity.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "engine/graphics.h"
#include "dungeon/level.h"
#include "dungeon/item.h"
#include "dungeon/monster/death.h"
#include "dungeon/monster/death_frames.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"

/* Advance the entity along its path and update its movement state. */
void advance_entity_path_state(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 distance;
    s32 flags;
    s32 old_x;
    s32 old_y;
    s32 step_count;
    u16 energy;

    if (((s8)actor->movement_queue_state) <= 0) {
        return;
    }
    if ((s32)actor->movement_queue_state <= actor->action_param) {
        return;
    }

    if (sprite->frameTable != death_direction_frames) {
        sprite->frameTable = death_direction_frames;
        select_sprite_entry(sprite,
                      death_direction_frames[VIEW_DIRECTION(actor->facing)],
                      0);
    }

    if (sprite->tile_x == actor->path_x[actor->action_param] &&
        sprite->tile_y == actor->path_y[actor->action_param]) {
        energy = actor->ground_height; body->height_offset.parts.high += 0x20;
        actor->ground_height = energy - 0x20; actor->action_param++;
    } else {
        flags = actor->flags1C;
        old_x = sprite->tile_x;
        old_y = sprite->tile_y;
        distance = 0x3000;
        if (flags & ACTOR_PLAYER_SIDE) {
            distance = 0x300;
        }

        update_map_cell_flags_with_item_limit(old_x, old_y, distance);

        sprite->tile_x = actor->path_x[actor->action_param];
        sprite->tile_y = actor->path_y[actor->action_param];
        actor->action_param += 1;

        cycle_map_cell_flags(sprite->tile_x, sprite->tile_y,
                      (actor->flags1C & ACTOR_PLAYER_SIDE) ? 0x300 : 0x3000);

        actor->facing =
            get_rounded_facing_and_rounding_flag(old_x, old_y, sprite->tile_x,
                          sprite->tile_y, &body->action_state_flags);
    }

    body->action_id = ACTOR_STATE_WALK;
    body->action_callback.handler = 0;
    actor->flags1C |= ACTOR_REFRESH_GROUND;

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
