#include "common.h"
#include "dungeon/player.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/level.h"
#include "dungeon/item.h"
#include "dungeon/player/position.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "dungeon/data.h"

#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/actor_status_flags.h"
#include "dungeon/player/action_handlers_data.h"
#include "dungeon/level/tile.h"
#include "shared/action_log_codes.h"
#include "shared/audio_commands.h"

/* Checks the next tile and updates the actor's movement state and directional animation. */
void begin_player_push(PlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor,
                       s16 move_state) {
    s32 direction_index;
    s32 next_x;
    s32 next_y;
    ActorRecord *target;
    s16 *x_step;
    s16 *y_step;
    u8 *frames;

    sprite->frameTable = player_push_frames;
    player->actor.action_id = PLAYER_STATE_PUSH;
    player->actor.action_phase = PLAYER_PUSH_IN_VAIN;
    player->actor.action_callback.handler = NULL;

    if (move_state != STEP_BLOCKED) {
        direction_index = FACING_DIRECTION(actor->creature.facing);
        x_step = &dir_step_x[direction_index];
        next_x = sprite->tile_x + (u16)*x_step;
        y_step = &dir_step_y[direction_index];
        next_y = sprite->tile_y + (u16)*y_step;
        target = find_eligible_actor_at_tile_and_height(actor, next_x & 0xFFFF, next_y & 0xFFFF,
                                                        actor->creature.ground_height);
        if (target != NULL) {
            if (can_push_adjacent_actor(actor, target, next_x, next_y,
                                        actor->creature.ground_height) != 0) {
                player->carried_or_pushed_object = target;
                update_map_cell_flags_with_item_limit(sprite->tile_x,
                                                      sprite->tile_y, TILE_PLAYER_SIDE_COUNT_MASK);
                sprite->tile_x += *x_step;
                sprite->tile_y += *y_step;
                set_tile_flags_or_count_occupant(sprite->tile_x,
                                                 sprite->tile_y, TILE_PLAYER_SIDE_COUNT_MASK);

                actor->creature.state_flags |= ACTOR_REFRESH_GROUND;
                g_dungeon_status.movement_frames_left = 32;
                g_dungeon_status.flags |= TURN_PLAYER_STEP;
                player->actor.action_phase = PLAYER_PUSH_LEAN;
                sprite->frameTable = player_push_start_frames;
                player->actor.action_timer = 4;
                append_packed_action_record(actor, LOG_ACTION_MOVE, 0, 0);
                play_sound_if_enabled(AUDIO_PUSH);
                check_tile_entry_at_adjusted_height(player, position, sprite, actor);
            }
        }
    }

    frames = sprite->frameTable;
    set_sprite_animation_frame(
        sprite,
        frames
            [VIEW_DIRECTION(actor->creature.facing)],
        0, PLAYER_SPRITE_SLOT);
}
