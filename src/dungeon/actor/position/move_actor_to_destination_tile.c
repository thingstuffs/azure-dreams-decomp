#include "dungeon/data.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/player.h"
#include "dungeon/actor/position.h"
#include "dungeon/player/object.h"

/* Move the actor toward the destination tile and finish movement when the timer expires. */
void move_actor_to_destination_tile(PlayerRecord *player, ObjectPosition *motion, SpriteFrameState *sprite, void *context) {
    u16 actor_flags;

    if (g_dungeon_status.flags & 0x80) {
        g_dungeon_status.movement_frames_left = 0;
    }
    if (g_dungeon_status.movement_frames_left != 0) {
        motion->velocity_x.v = ((s32) ((((sprite->tile_x << 6) + 0x20) << 0x10)
            - motion->x.v) / (s16) g_dungeon_status.movement_frames_left);
        motion->velocity_y.v = ((s32) ((((sprite->tile_y << 6) + 0x20) << 0x10)
            - motion->y.v) / (s16) g_dungeon_status.movement_frames_left);
    }
    actor_flags = player->actor.action_work.player.input_flags;
    if (!(actor_flags & 0x10)) {
        player->actor.action_work.player.input_flags = actor_flags | 1;
    }
    g_dungeon_status.movement_frames_left--;
    if ((s16)g_dungeon_status.movement_frames_left <= 0) {
        g_dungeon_status.movement_frames_left = 0;
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        sprite->flags |= SPRITE_ANIM_ENDED;
        if (player->trap_index >= 0) {
            begin_player_trap_trigger(player, motion, sprite, context);
            return;
        }
        player->actor.action_callback.handler = destination_motion_resume_address;
    }
}
