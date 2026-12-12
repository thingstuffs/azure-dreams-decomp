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

/* Moves the actor and updates its animation, movement state, and map flags. */
void update_actor_movement_and_map_flags(ActorRecord *obj, ObjectPosition *move_mode, SpriteFrameState *actor, ActorRecord *map)
{
    GameWork *globals;
    register s16 movement_kind;
    register s16 move_result;
    register DungeonGlobalStatus *move_state;
    DungeonGlobalStatus *updated_state;
    register void **anim_table;
    register s32 direction;

    globals = &g_game_work;
    clear_pending_action_event();
    move_result = classify_adjacent_tile_height(map->facing, move_mode, actor, map->ground_height, 0x20);
    movement_kind = (s16)move_result;
    if (movement_kind > 0) {
        obj->action_phase = 0;
        update_map_cell_flags_with_item_limit(actor->tile_x, actor->tile_y, 0x300);
        {
            s16 step_index;

            step_index = (map->facing >> 8) & 0xE;
            actor->tile_x = actor->tile_x + dir_step_x[step_index >> 1];
            actor->tile_y = actor->tile_y + dir_step_y[step_index >> 1];
        }
        cycle_map_cell_flags(actor->tile_x, actor->tile_y, 0x300);

        move_state = &g_dungeon_status;
        move_state->flags |= 8;
        obj->unk_8C.word = 0;

        if (movement_kind != 4) {
            if (GAME_STATE->log.head.flags & 2) {
                void **anim_entry;

                move_state->flags |= 0x80;
                anim_table = actor_default_frames;
                if (actor->frameTable != anim_table) {
                    actor->frameTable = anim_table;
                    direction = (globals->view.camera_rotation.parts.viewAngle + map->facing + 0x100) >> 9;
                    anim_entry = anim_table + (direction & 7);
                    select_record_entry_and_value(actor, *anim_entry, 0);
                }
            } else if ((globals->buttons & 0x20) && check_action_available_without_nearby_actor()) {
                register void **alternate_anim;

                move_state->flags |= 0x80;
                alternate_anim = actor_default_frames;
                actor->frameTable = alternate_anim;
                direction = (globals->view.camera_rotation.parts.viewAngle + map->facing + 0x100) >> 9;
                select_record_entry_and_value(actor, alternate_anim[direction & 7], 0);
            } else {
                move_result = 5;
                obj->action_phase = 10;
            }
        }

        {
            s16 move_kind;

            updated_state = &g_dungeon_status;
            move_kind = (s16)move_result;
            if ((updated_state->flags & 0x80) || move_kind == 1) {
                process_unflagged_linked_entries_alt(map->next_actor_header);
                process_unflagged_linked_entries(map->next_actor_header);
                if (!(updated_state->flags & 0x80)) {
                    actor->frameTable = actor_default_frames;
                    direction = (g_game_work.view.camera_rotation.parts.viewAngle + map->facing + 0x100) >> 9;
                    select_record_entry_and_value(actor, actor_default_frames[direction & 7], 0);
                    obj->action_id = 0x35;
                } else {
                    obj->action_id = 0x35;
                }
                updated_state->movement_frames_left = 8;
            } else {
                obj->action_state_flags |= 0xC;
                actor->frameTable = actor_default_frames + 8;
                direction = (g_game_work.view.camera_rotation.parts.viewAngle + map->facing + 0x100) >> 9;
                select_record_entry_and_value(actor, (actor_default_frames + 8)[direction & 7], 0);
                if (move_kind < 4) {
                    obj->unk_A0.parts.high |= 1;
                } else if (move_kind == 2 || move_kind == 4) {
                    obj->action_phase = 8;
                }
                check_tile_entry_at_adjusted_height(obj, move_mode, actor, map);
                {
                    g_dungeon_status.movement_frames_left = 8;
                    obj->action_id = 0x36;
                    obj->action_timer = 2;
                    map->flags1C |= 0x40000000;
                    append_packed_action_record(map, 8, 0, 0);
                }
                return;
            }
            append_packed_action_record(map, 8, 0, 0);
        }
    } else {
        void **idle_anim;

        idle_anim = actor_default_frames;
        actor->frameTable = idle_anim;
        direction = (globals->view.camera_rotation.parts.viewAngle + map->facing + 0x100) >> 9;
        select_record_entry_and_value(actor, idle_anim[direction & 7], 0);
        obj->unk_8C.word = (s32)destination_motion_resume_address;
        return;
    }

    check_tile_entry_at_adjusted_height(obj, move_mode, actor, map);
    map->flags1C |= 0x40000000;
    g_dungeon_status.flags |= 0x812;
}
