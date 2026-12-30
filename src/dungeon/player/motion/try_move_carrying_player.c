#include "shared/actor_status_flags.h"
#include "shared/game_state.h"
#include "dungeon/player/input.h"
#include "dungeon/level.h"

struct SpriteFrameState;
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/sys_flags.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "dungeon/player/motion.h"
#include "dungeon/system.h"
#include "dungeon/item.h"
#include "dungeon/player/position.h"
#include "engine/graphics.h"

#include "shared/dungeon_floor.h"
#include "shared/gpu_packets.h"

#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/player/familiar_frames.h"
#include "shared/pad_state.h"
#include "dungeon/player/action_handlers_data.h"
#include "dungeon/level/tile.h"
#include "shared/action_log_codes.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/player.h"

/* Move the carrying player one tile. Walk on level or fast moves, use the step action for other height changes and
 * resume carrying input if blocked. */
void move_carrying_player_forward(PlayerRecord *player, ObjectPosition *motion, SpriteFrameState *sprite,
                                  ActorRecord *actor_data) {
    GameWork *game_work;
    s16 move_result;
    u8 direction_index;
    u8 tile_x;

    game_work = &g_game_work;
    move_result = classify_adjacent_tile_height(actor_data->creature.facing, motion, sprite,
                                                actor_data->creature.ground_height, HEIGHT_STEP);

    if (move_result > STEP_NONE) {
        update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y, TILE_PLAYER_SIDE_COUNT_MASK);

        direction_index = FACING_DIRECTION(actor_data->creature.facing);
        tile_x = sprite->tile_x;
        tile_x += dir_step_x[direction_index];
        sprite->tile_x = tile_x;
        sprite->tile_y += dir_step_y[direction_index];

        set_tile_flags_or_count_occupant(sprite->tile_x, sprite->tile_y, TILE_PLAYER_SIDE_COUNT_MASK);

        g_dungeon_status.flags |= TURN_PLAYER_STEP;
        player->actor.action_callback.handler = NULL;

        if (move_result != STEP_DROP) {
            if (GAME_STATE->log.head.flags & LOG_RESTORE) {
                g_dungeon_status.flags |= TURN_FAST;
            } else if ((game_work->controller.held & PAD_CIRCLE) && check_fast_turn_allowed()) {
                g_dungeon_status.flags |= TURN_FAST;
            }
        }

        if ((g_dungeon_status.flags & TURN_FAST) || (move_result == STEP_LEVEL)) {
            if (sprite->frameTable != player_carry_move_frames) {
                sprite->frameTable = player_carry_move_frames;
                direction_index = VIEW_DIRECTION(actor_data->creature.facing);
                set_sprite_animation_frame(sprite, player_carry_move_frames[direction_index], 0, PLAYER_SPRITE_SLOT);
            }
            advance_party_turn_fractions(actor_data->creature.next_actor_header);
            advance_non_party_turn_fractions(actor_data->creature.next_actor_header);
            g_dungeon_status.movement_frames_left = 8;
            player->actor.action_id = PLAYER_STATE_CARRY_WALK;
        } else {
            player->actor.action_state_flags |= ACTION_NO_GRAVITY | ACTION_NO_LANDING;
            sprite->flags |= SPRITE_ANIM_ENDED;
            check_tile_entry_at_adjusted_height(player, motion, sprite, actor_data);
            if (move_result == STEP_DOWN) {
                player->actor.action_phase = PLAYER_HOP_LOW_BEGIN;
            }
            g_dungeon_status.movement_frames_left = 8;
            player->actor.action_id = PLAYER_STATE_CARRY_STEP;
            actor_data->creature.state_flags |= ACTOR_REFRESH_GROUND;
            append_packed_action_record(actor_data, LOG_ACTION_MOVE, 0, 0);
            return;
        }

        append_packed_action_record(actor_data, LOG_ACTION_MOVE, 0, 0);
    } else {
        sprite->frameTable = player_carry_frames;
        direction_index =
            NEAREST_DIRECTION(game_work->view.camera_rotation.parts.viewAngle + actor_data->creature.facing);
        set_sprite_animation_frame(sprite, player_carry_frames[direction_index], 0, PLAYER_SPRITE_SLOT);
        player->actor.action_callback.player_handler = handle_carrying_player_input;
        return;
    }

    restore_actor_script_when_unblocked();
    check_tile_entry_at_adjusted_height(player, motion, sprite, actor_data);
    actor_data->creature.state_flags |= ACTOR_REFRESH_GROUND;
    g_dungeon_status.flags |= TURN_ACTORS_DUE | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
}
