#include "shared/dungeon_actor_callbacks.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/player.h"
#include "dungeon/level.h"
#include "dungeon/player/item.h"
#include "engine/graphics.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "dungeon/data.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Updates movement toward a target tile and advances the actor's animation state. */
void update_player_height_step(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *stats_actor) {
    s32 coord_or_ticks;
    s32 motion_value;
    s32 launch_state;

    switch (actor->action_phase) {
    case PLAYER_HOP_BEGIN:
    case PLAYER_HOP_LOW_BEGIN:
    case PLAYER_HOP_HIGH_BEGIN:
        if (sprite->flags & SPRITE_ANIM_DONE) {
            launch_state = actor->action_phase;
            if (launch_state == PLAYER_HOP_BEGIN) {
                motion->velocity_z.v = -0x100000;
            } else {
                motion_value = PLAYER_HOP_LOW_BEGIN;
                if (launch_state != motion_value) {
                    motion_value = -0x140000;
                } else {
                    motion_value = -0x80000;
                }
                motion->velocity_z.v = motion_value;
            }
            process_unflagged_linked_entries_alt(stats_actor->next_actor_header);
            process_unflagged_linked_entries(stats_actor->next_actor_header);
            g_dungeon_status.flags |= TURN_ACTORS_DUE | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
            actor->action_state_flags &= ~(ACTION_NO_GRAVITY | ACTION_NO_LANDING);
            sprite->frameTable = player_height_step_frames;
            set_sprite_animation_frame(sprite, player_height_step_frames[VIEW_DIRECTION(stats_actor->facing)], 0, 1);
            actor->action_phase++;
            play_sound_if_enabled(0x50A);
            return;
        }
    /* fallthrough */
    default:
        return;
    case PLAYER_HOP_MOVE:
    case PLAYER_HOP_LOW_MOVE:
    case PLAYER_HOP_HIGH_MOVE:
        if (g_dungeon_status.movement_frames_left != 0) {
            motion_value = tile_origin(sprite->tile_x);
            coord_or_ticks = motion->x.w.i;
            coord_or_ticks -= TILE_SIZE / 2;
            motion_value = (motion_value - coord_or_ticks) << 0x10;
            motion->velocity_x.v = motion_value / g_dungeon_status.movement_frames_left;
            coord_or_ticks = motion->y.w.i;
            motion_value = sprite->tile_y;
            coord_or_ticks -= TILE_SIZE / 2;
            motion_value <<= 6;
            motion_value -= coord_or_ticks;
            coord_or_ticks = g_dungeon_status.movement_frames_left;
            motion_value <<= 0x10;
            motion->velocity_y.v = motion_value / coord_or_ticks;
        }
        g_dungeon_status.movement_frames_left--;
        if (g_dungeon_status.movement_frames_left <= 0) {
            g_dungeon_status.movement_frames_left = 0;
            motion->velocity_y.v = 0;
            motion->velocity_x.v = 0;
            set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
            if (actor->action_phase >= PLAYER_HOP_HIGH_BEGIN) {
                sprite->frameTable = player_landing_frame_set;
                set_sprite_animation_frame(sprite, player_landing_frame_set[VIEW_DIRECTION(stats_actor->facing)],
                    0, 1);
                actor->action_phase++;
                g_dungeon_status.movement_frames_left = 1;
                return;
            }
            if (collect_ground_item(actor, motion, sprite, stats_actor) > 0) {
                actor->action_callback.player_handler = handle_player_input;
            }
            return;
        }
        return;
    case PLAYER_HOP_HIGH_LAND:
        if (sprite->flags & SPRITE_ANIM_DONE) {
            g_dungeon_status.movement_frames_left = 0;
            if (collect_ground_item(actor, motion, sprite, stats_actor) > 0) {
                actor->action_callback.player_handler = handle_player_input;
            }
            return;
        }
        return;
    }
}
