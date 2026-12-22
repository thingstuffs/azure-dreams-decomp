#include "shared/dungeon_actor_callbacks.h"
#include "shared/game_state.h"
#include "dungeon/player/position.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/sys_flags.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "records/Rec_D_80082E80.h"
#include "shared/entity.h"
#include "dungeon/player.h"
#include "dungeon/player/item.h"
#include "dungeon/player/object.h"
#include "engine/graphics.h"
#include "dungeon/globals.h"

/* Move toward the target tile, update the animation, and finish when the timer expires. */
void advance_normal_tile_center_motion(PlayerRecord *entity, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *stats_actor) {
    DungeonGlobalStatus *late_status;
    s32 frames_left;
    s32 x_velocity;
    s32 y_position;
    s32 move_frames;
    s16 timer;
    u16 flags;

    if (g_dungeon_status.flags & 0x80) {
        g_dungeon_status.movement_frames_left = 0;
    }

    timer = g_dungeon_status.movement_frames_left;
    if (timer != 0) {
        x_velocity =
            ((((sprite->tile_x << 6) + 0x20) << 16) -
             motion->x.v) /
            timer;
        y_position = motion->y.v;
        motion->velocity_x.v = x_velocity;
        move_frames = g_dungeon_status.movement_frames_left;
        motion->velocity_y.v =
            ((((sprite->tile_y << 6) + 0x20) << 16) -
             y_position) /
            move_frames;
    }

    if (entity->actor.action_work.player.input_flags & 0x100) {
        frames_left = g_dungeon_status.movement_frames_left;
        if (((GAME_STATE->log.head.flags & 8) && frames_left == 3) ||
            (!(GAME_STATE->log.head.flags & 8) && frames_left == 6)) {
            begin_wake_nearby_monsters(&entity->actor, motion, sprite, stats_actor);
            return;
        }
    }

continue_update:
    flags = entity->actor.action_work.player.input_flags;
    if (!(flags & 0x10)) {
        if (sprite->frameTable != player_tile_motion_frames) {
            entity->actor.action_work.player.input_flags = flags | 1;
            sprite->frameTable = player_tile_motion_frames;
            set_sprite_animation_frame(
                sprite,
                player_tile_motion_frames[VIEW_DIRECTION(stats_actor->facing)],
                0,
                1);
        }
    }

    late_status = &g_dungeon_status;
    late_status->movement_frames_left--;
    if ((s16)late_status->movement_frames_left > 0) {
        return;
    }

    late_status->movement_frames_left = 0;
    motion->velocity_z.v = 0;
    motion->velocity_y.v = 0;
    motion->velocity_x.v = 0;
    set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);

    sprite->flags |= SPRITE_ANIM_ENDED;
    if ((s16)collect_ground_item(entity, motion, sprite, stats_actor) > 0) {
        entity->actor.action_callback.player_handler = handle_player_input;
    }
}
