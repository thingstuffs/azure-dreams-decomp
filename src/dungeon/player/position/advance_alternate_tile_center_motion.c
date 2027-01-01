#include "common.h"
#include "dungeon/player/input.h"
#include "dungeon/player/position.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/player.h"
#include "dungeon/player/item.h"
#include "dungeon/player/object.h"
#include "engine/graphics.h"
#include "dungeon/globals.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* Move to tile center over the remaining frames, then check for a ground item and resume carrying input if the
 * check returns positive. */
void update_alternate_tile_center_motion(PlayerRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite,
                                         ActorRecord *stats_actor) {
    if (g_dungeon_status.flags & TURN_FAST) {
        g_dungeon_status.movement_frames_left = 0;
    }
    if (g_dungeon_status.movement_frames_left != 0) {
        motion->velocity_x.v =
            ((tile_center(sprite->tile_x) << 16) - motion->x.v) / g_dungeon_status.movement_frames_left;
        motion->velocity_y.v =
            ((tile_center(sprite->tile_y) << 16) - motion->y.v) / g_dungeon_status.movement_frames_left;
    }
    if ((actor->actor.action_work.player.input_flags & PLAYER_WAKE_DUE) &&
        (g_dungeon_status.movement_frames_left == 6)) {
        begin_wake_sleepers_by_room_index(&actor->actor, motion, sprite, stats_actor);
        return;
    }
    if (!(actor->actor.action_work.player.input_flags & PLAYER_ON_GROUND)) {
        u8 *old_anim_table = sprite->frameTable;
        u8 *anim_table = player_alternate_motion_frames;
        if (old_anim_table != anim_table) {
            sprite->frameTable = anim_table;
            set_sprite_animation_frame(sprite, anim_table[VIEW_DIRECTION(stats_actor->creature.facing)], 0,
                                       PLAYER_SPRITE_SLOT);
        }
    }
    g_dungeon_status.movement_frames_left--;
    if (g_dungeon_status.movement_frames_left <= 0) {
        g_dungeon_status.movement_frames_left = 0;
        motion->velocity_x.v = motion->velocity_y.v = motion->velocity_z.v = 0;
        set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
        if (collect_ground_item(actor, motion, sprite, stats_actor) > 0) {
            actor->actor.action_callback.player_handler = handle_carrying_player_input;
        }
    }
}
