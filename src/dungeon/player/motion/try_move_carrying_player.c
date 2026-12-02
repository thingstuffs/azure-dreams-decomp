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
#include "records/Rec_D_80082E80.h"
#include "dungeon/player/motion.h"
#include "dungeon/system.h"
#include "dungeon/item.h"
#include "dungeon/player/position.h"
#include "engine/graphics.h"

#include "shared/dungeon_floor.h"
#include "shared/gpu_packets.h"
extern u8 player_carry_frames[8];

#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"

extern s16 classify_adjacent_tile_height(s16, void *,struct SpriteFrameState *, s16, s32);

/* Synthetic batch key: func_800869DC; true rowbase link symbol: try_move_carrying_player. */
/* Attempts a move and updates the actor position, animation, and movement state. */
void try_move_carrying_player(ActorRecord *controller, void *actor_id, SpriteFrameState *actor, ActorRecord *actor_data) {
    GameWork *dungeon_state;
    s16 move_result;
    u8 direction_index;
    u8 tile_x;

    dungeon_state = &g_game_work;
    move_result = classify_adjacent_tile_height(actor_data->facing, actor_id, actor,
                           actor_data->ground_height, 0x20);

    if (move_result > 0) {
        update_map_cell_flags_with_item_limit(actor->tile_x, actor->tile_y, 0x300);

        direction_index = ((u16)actor_data->facing >> 8) & 0xE;
        tile_x = actor->tile_x;
        tile_x += dir_step_x[direction_index >> 1];
        actor->tile_x = tile_x;
        actor->tile_y += dir_step_y[direction_index >> 1];

        cycle_map_cell_flags(actor->tile_x, actor->tile_y, 0x300);

        g_dungeon_status.flags |= 8;
        controller->unk_8C.word = 0;

        if (move_result != 4) {
            if (GAME_STATE->log.head.flags & 2) {
                g_dungeon_status.flags |= 0x80;
            } else if ((dungeon_state->buttons & 0x20) && check_action_available_without_nearby_actor()) {
                g_dungeon_status.flags |= 0x80;
            }
        }

        if ((g_dungeon_status.flags & 0x80) || (move_result == 1)) {
            if (actor->frameTable != player_carry_move_frames) {
                actor->frameTable = player_carry_move_frames;
                direction_index = ((g_game_work.view.camera_rotation.parts.viewAngle + actor_data->facing + 0x100) >> 9) & 7;
                set_sprite_animation_frame(actor, player_carry_move_frames[direction_index], 0, 1);
            }
            process_unflagged_linked_entries_alt(actor_data->next_actor_header);
            process_unflagged_linked_entries(actor_data->next_actor_header);
            g_dungeon_status.movement_frames_left = 8;
            controller->action_id = 0x1D;
        } else {
            controller->action_state_flags |= 0xC;
            actor->flags |= 0x4000;
            check_tile_entry_at_adjusted_height(controller, actor_id, actor, actor_data);
            if (move_result == 2) {
                controller->action_phase = 8;
            }
            g_dungeon_status.movement_frames_left = 8;
            controller->action_id = 0x1E;
            actor_data->flags1C |= ACTOR_REFRESH_GROUND;
            append_packed_action_record(actor_data, 8, 0, 0);
            return;
        }

        append_packed_action_record(actor_data, 8, 0, 0);
    } else {
        actor->frameTable = player_carry_frames;
        direction_index = ((dungeon_state->view.camera_rotation.parts.viewAngle + actor_data->facing + 0x100) >> 9) & 7;
        set_sprite_animation_frame(actor, player_carry_frames[direction_index], 0, 1);
        controller->unk_8C.address = handle_carrying_player_input;
        return;
    }

    clear_pending_action_event();
    check_tile_entry_at_adjusted_height(controller, actor_id, actor, actor_data);
    actor_data->flags1C |= ACTOR_REFRESH_GROUND;
    g_dungeon_status.flags |= 0x812;
}
