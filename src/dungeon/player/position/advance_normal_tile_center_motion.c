#include "shared/dungeon_actor_callbacks.h"
#include "shared/game_state.h"
#include "dungeon/player/position.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/sys_flags.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/player.h"
#include "dungeon/player/item.h"
#include "dungeon/player/object.h"
#include "engine/graphics.h"
#include "dungeon/globals.h"
#include "dungeon/level/movement_limits.h"
#include "shared/action_log_codes.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Switch frames when airborne. At tile center, mark the animation ended before checking for an item.
 * Resume normal input only if the check returns positive. */
void update_normal_tile_center_motion(PlayerRecord *entity, ObjectPosition *motion, SpriteFrameState *sprite,
                                      ActorRecord *stats_actor) {
    DungeonGlobalStatus *late_status;
    s32 frames_left;
    s32 x_velocity;
    s32 y_position;
    s32 move_frames;
    s16 timer;
    u16 input_flags;

    if (g_dungeon_status.flags & TURN_FAST) {
        g_dungeon_status.movement_frames_left = 0;
    }

    timer = g_dungeon_status.movement_frames_left;
    if (timer != 0) {
        x_velocity =
            ((tile_center(sprite->tile_x) << 16) -
             motion->x.v) /
            timer;
        y_position = motion->y.v;
        motion->velocity_x.v = x_velocity;
        move_frames = g_dungeon_status.movement_frames_left;
        motion->velocity_y.v =
            ((tile_center(sprite->tile_y) << 16) -
             y_position) /
            move_frames;
    }

    if (entity->actor.action_work.player.input_flags & PLAYER_WAKE_DUE) {
        frames_left = g_dungeon_status.movement_frames_left;
        if (((GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE) && frames_left == 3) ||
            (!(GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE) && frames_left == 6)) {
            begin_wake_sleepers_by_room_index(&entity->actor, motion, sprite, stats_actor);
            return;
        }
    }

    input_flags = entity->actor.action_work.player.input_flags;
    if (!(input_flags & PLAYER_ON_GROUND)) {
        if (sprite->frameTable != player_tile_motion_frames) {
            entity->actor.action_work.player.input_flags = input_flags | PLAYER_LANDING_DUE;
            sprite->frameTable = player_tile_motion_frames;
            set_sprite_animation_frame(
                sprite,
                player_tile_motion_frames[VIEW_DIRECTION(stats_actor->creature.facing)],
                0,
                PLAYER_SPRITE_SLOT);
        }
    }

    late_status = &g_dungeon_status;
    late_status->movement_frames_left--;
    if (late_status->movement_frames_left > 0) {
        return;
    }

    late_status->movement_frames_left = 0;
    motion->velocity_z.v = 0;
    motion->velocity_y.v = 0;
    motion->velocity_x.v = 0;
    set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);

    sprite->flags |= SPRITE_ANIM_ENDED;
    if (collect_ground_item(entity, motion, sprite, stats_actor) > 0) {
        entity->actor.action_callback.player_handler = handle_player_input;
    }
}
