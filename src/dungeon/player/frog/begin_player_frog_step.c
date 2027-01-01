#include "dungeon/player/actor_sprite_sources.h"
#include "common.h"
#include "shared/game_state.h"
#include "slus.h"
#include "shared/sprite_frame_state.h"
#include "shared/sys_flags.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/actor.h"
#include "dungeon/system.h"
#include "dungeon/level.h"
#include "dungeon/item.h"
#include "dungeon/player/position.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"

#include "dungeon/data.h"
#include "shared/actor_status_flags.h"
#include "shared/pad_state.h"
#include "dungeon/player/action_handlers_data.h"
#include "dungeon/level/tile.h"
#include "shared/action_log_codes.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/actor/motion.h"

/* Starts the frog player's step onto an open tile ahead: moves its occupancy mark and picks the hop or the fast
 * walk. If the way is blocked, gives control back to the player. */
void begin_player_frog_step(PlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite,
                            ActorRecord *actor) {
    GameWork *globals;
    s16 movement_kind;
    s16 move_result;
    DungeonGlobalStatus *move_state;
    DungeonGlobalStatus *updated_state;
    SpriteSourceEntry **anim_table;
    s32 direction;

    globals = &g_game_work;
    restore_actor_script_when_unblocked();
    move_result = classify_adjacent_tile_height(actor->creature.facing, position, sprite, actor->creature.ground_height,
                                                HEIGHT_STEP);
    movement_kind = move_result;
    if (movement_kind > STEP_NONE) {
        s16 step_index;
        s16 move_kind;

        player->actor.action_phase = 0;
        update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y, TILE_PLAYER_SIDE_COUNT_MASK);

        step_index = FACING_DIRECTION(actor->creature.facing);
        sprite->tile_x += dir_step_x[step_index];
        sprite->tile_y += dir_step_y[step_index];
        set_tile_flags_or_count_occupant(sprite->tile_x, sprite->tile_y, TILE_PLAYER_SIDE_COUNT_MASK);

        move_state = &g_dungeon_status;
        move_state->flags |= TURN_PLAYER_STEP;
        player->actor.action_callback.handler = NULL;

        if (movement_kind != STEP_DROP) {
            if (GAME_STATE->log.head.flags & LOG_RESTORE) {
                SpriteSourceEntry **anim_entry;

                move_state->flags |= TURN_FAST;
                anim_table = player_frog_direction_frames;
                if (sprite->frameTable != anim_table) {
                    sprite->frameTable = anim_table;
                    direction =
                        (globals->view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >>
                        DIRECTION_SHIFT;
                    anim_entry = anim_table + (direction & DIRECTION_MASK);
                    select_record_entry_and_value(sprite, *anim_entry, 0);
                }
            } else if ((globals->controller.held & PAD_CIRCLE) && check_fast_turn_allowed()) {
                SpriteSourceEntry **fast_turn_frames;

                move_state->flags |= TURN_FAST;
                fast_turn_frames = player_frog_direction_frames;
                sprite->frameTable = fast_turn_frames;
                direction = (globals->view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >>
                            DIRECTION_SHIFT;
                select_record_entry_and_value(sprite, fast_turn_frames[direction & DIRECTION_MASK], 0);
            } else {
                move_result = STEP_FROG_HOP;
                player->actor.action_phase = PLAYER_HOP_HIGH_BEGIN;
            }
        }

        updated_state = &g_dungeon_status;
        move_kind = move_result;
        if ((updated_state->flags & TURN_FAST) || move_kind == STEP_LEVEL) {
            advance_party_turn_fractions(actor->creature.next_actor_header);
            advance_non_party_turn_fractions(actor->creature.next_actor_header);
            if (!(updated_state->flags & TURN_FAST)) {
                sprite->frameTable = player_frog_direction_frames;
                direction =
                    (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >>
                    DIRECTION_SHIFT;
                select_record_entry_and_value(sprite, player_frog_direction_frames[direction & DIRECTION_MASK], 0);
                player->actor.action_id = PLAYER_STATE_FROG_WALK;
            } else {
                player->actor.action_id = PLAYER_STATE_FROG_WALK;
            }
            updated_state->movement_frames_left = 8;
        } else {
            player->actor.action_state_flags |= ACTION_NO_GRAVITY | ACTION_NO_LANDING;
            sprite->frameTable = player_frog_direction_frames + DIRECTION_COUNT;
            direction = (g_game_work.view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >>
                        DIRECTION_SHIFT;
            select_record_entry_and_value(
                sprite, (player_frog_direction_frames + DIRECTION_COUNT)[direction & DIRECTION_MASK], 0);
            if (move_kind < STEP_DROP) {
                player->actor.action_work.player.input_flags |= PLAYER_LANDING_DUE;
            } else if (move_kind == STEP_DOWN || move_kind == STEP_DROP) {
                player->actor.action_phase = PLAYER_HOP_LOW_BEGIN;
            }
            check_tile_entry_at_adjusted_height(player, position, sprite, actor);
            g_dungeon_status.movement_frames_left = 8;
            player->actor.action_id = PLAYER_STATE_FROG_HOP_TO_TILE;
            player->actor.action_timer = 2;
            actor->creature.state_flags |= ACTOR_REFRESH_GROUND;
            append_packed_action_record(actor, LOG_ACTION_MOVE, 0, 0);
            return;
        }
        append_packed_action_record(actor, LOG_ACTION_MOVE, 0, 0);
    } else {
        SpriteSourceEntry **idle_anim;

        idle_anim = player_frog_direction_frames;
        sprite->frameTable = idle_anim;
        direction = (globals->view.camera_rotation.parts.viewAngle + actor->creature.facing + ANGLE_STEP / 2) >>
                    DIRECTION_SHIFT;
        select_record_entry_and_value(sprite, idle_anim[direction & DIRECTION_MASK], 0);
        player->actor.action_callback.player_handler = update_actor_commands_and_facing;
        return;
    }

    check_tile_entry_at_adjusted_height(player, position, sprite, actor);
    actor->creature.state_flags |= ACTOR_REFRESH_GROUND;
    g_dungeon_status.flags |= TURN_ACTORS_DUE | TURN_PLAYER_ACTED | TURN_COUNT_DUE;
}
