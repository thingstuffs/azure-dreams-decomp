#include "shared/dungeon_actor_callbacks.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"

#include "engine/graphics.h"
#include "dungeon/player/object.h"
#include "dungeon/level.h"
#include "dungeon/player/item.h"
#include "dungeon/player.h"
#include "dungeon/player/input.h"
#include "dungeon/data.h"
#include "dungeon/player/familiar_frames.h"
#include "dungeon/level/movement_limits.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/terrain_surface_height_api.h"


/* Updates timed movement and directional animation, then selects the next handler. */
void update_carrying_player_step(PlayerRecord *entity_in, ObjectPosition *motion_in, SpriteFrameState *sprite_in, PlayerRecord *actor_in) {
    PlayerRecord *entity = entity_in;
    ObjectPosition *motion = motion_in;
    SpriteFrameState *sprite = sprite_in;
    PlayerRecord *actor = actor_in;
    s32 vertical_speed;
    u8 phase;
    s32 start_y;
    u8 *anim_table;
    PlayerActionHandler next_handler;
    u8 *frames;
    u8 *landing_frames;

    phase = entity->actor.action_phase;
    switch (phase) {
    case PLAYER_HOP_BEGIN:
    case PLAYER_HOP_LOW_BEGIN:
    case PLAYER_HOP_HIGH_BEGIN:
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            return;
        }
        phase = entity->actor.action_phase;
        vertical_speed = PLAYER_HOP_LOW_BEGIN;
        if (phase == PLAYER_HOP_BEGIN) {
            vertical_speed = -0x100000;
        } else {
            if (phase != vertical_speed) {
                vertical_speed = -0x140000;
            } else {
                vertical_speed = -0x80000;
            }
        }
        motion->velocity_z.v = vertical_speed;
        if (actor->actor.flags1C & ACTOR_CARRYING) {
            anim_table = player_throw_frame_set;
        } else {
            anim_table = player_height_step_frames;
        }
        sprite->frameTable = anim_table;
        process_unflagged_linked_entries_alt(actor->actor.next_actor_header);
        process_unflagged_linked_entries(actor->actor.next_actor_header);
        g_dungeon_status.flags |= TURN_ACTORS_DUE | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
        entity->actor.action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
        frames = sprite->frameTable;
        set_sprite_animation_frame(sprite, frames[VIEW_DIRECTION(actor->actor.facing)], 0, 1);
        entity->actor.action_phase++;
        return;
    case PLAYER_HOP_MOVE:
    case PLAYER_HOP_LOW_MOVE:
    case PLAYER_HOP_HIGH_MOVE:
        if (g_dungeon_status.movement_frames_left != 0) {
            s32 target_x;
            s32 start_x;
            target_x = sprite->tile_x;
            target_x <<= 6;
            start_x = motion->x.w.i;
            start_x -= TILE_SIZE / 2;
            motion->velocity_x.v = ((target_x - start_x) << 0x10) / g_dungeon_status.movement_frames_left;
            start_y = motion->y.w.i - TILE_SIZE / 2;
            motion->velocity_y.v = ((tile_origin(sprite->tile_y) - start_y)
                << 0x10) / g_dungeon_status.movement_frames_left;
        }
        g_dungeon_status.movement_frames_left--;
        if (g_dungeon_status.movement_frames_left > 0) {
            return;
        }
        g_dungeon_status.movement_frames_left = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        if (actor->actor.flags1C & ACTOR_CARRYING) {
            if (collect_ground_item(entity, motion, sprite, &actor->actor) <= 0) {
                return;
            }
            next_handler = handle_carrying_player_input;
            entity->actor.action_callback.player_handler = next_handler;
            return;
        }
        if (entity->actor.action_phase < PLAYER_HOP_HIGH_BEGIN) {
            if (collect_ground_item(entity, motion, sprite, &actor->actor) <= 0) {
                return;
            }
            next_handler = handle_player_input;
            entity->actor.action_callback.player_handler = next_handler;
            return;
        }
        sprite->frameTable = player_landing_frame_set;
        landing_frames = sprite->frameTable;
        set_sprite_animation_frame(sprite, landing_frames[VIEW_DIRECTION(actor->actor.facing)], 0, 1);
        g_dungeon_status.movement_frames_left = 1;
block_19:
        entity->actor.action_phase++;
        return;
    case PLAYER_HOP_HIGH_LAND:
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            return;
        }
        g_dungeon_status.movement_frames_left = 0;
block_22:
        if (collect_ground_item(entity, motion, sprite, &actor->actor) <= 0) {
            return;
        }
        next_handler = handle_player_input;
block_24:
        entity->actor.action_callback.player_handler = next_handler;
        return;
    }
}
