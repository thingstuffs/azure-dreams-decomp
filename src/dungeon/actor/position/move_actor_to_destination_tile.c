#include "dungeon/data.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/player.h"
#include "dungeon/actor/position.h"
#include "dungeon/player/object.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Move the actor toward the destination tile and finish movement when the timer expires. */
void move_actor_to_destination_tile(PlayerRecord *player, ObjectPosition *motion, SpriteFrameState *sprite,
                                    ActorRecord *actor) {
    u16 input_flags;

    if (g_dungeon_status.flags & TURN_FAST) {
        g_dungeon_status.movement_frames_left = 0;
    }
    if (g_dungeon_status.movement_frames_left != 0) {
        motion->velocity_x.v =
            ((tile_center(sprite->tile_x) << 16) - motion->x.v) / g_dungeon_status.movement_frames_left;
        motion->velocity_y.v =
            ((tile_center(sprite->tile_y) << 16) - motion->y.v) / g_dungeon_status.movement_frames_left;
    }
    input_flags = player->actor.action_work.player.input_flags;
    if (!(input_flags & PLAYER_ON_GROUND)) {
        player->actor.action_work.player.input_flags = input_flags | PLAYER_LANDING_DUE;
    }
    g_dungeon_status.movement_frames_left--;
    if (g_dungeon_status.movement_frames_left <= 0) {
        g_dungeon_status.movement_frames_left = 0;
        motion->velocity_z.v = 0;
        motion->velocity_y.v = 0;
        motion->velocity_x.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        sprite->flags |= SPRITE_ANIM_ENDED;
        if (player->trap_index >= 0) {
            begin_player_trap_trigger(player, motion, sprite, actor);
            return;
        }
        player->actor.action_callback.player_handler = update_actor_commands_and_facing;
    }
}
