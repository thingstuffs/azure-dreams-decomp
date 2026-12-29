#include "script_symbols.h"
#include "shared/runtime_dispatch.h"
#include "common.h"
#include "engine/entity.h"
#include "engine/item.h"
#include "engine/movie.h"
#include "engine/object.h"
#include "engine/runtime.h"
#include "engine/scene.h"
#include "engine/town.h"
#include "slus/data.h"
#include "slus/map_state.h"
#include "town/shop/position_object_initialization_g01134.h"
#include "town/map.h"
#include "town/map/resource.h"
#include "town/shop/state_entry_processing_g00562.h"

#include "town/scene.h"
#include "town/scene/resource.h"
#include "dungeon/actor.h"
#include "shared/action_log_codes.h"
#include "town/scene/resource_request_data.h"


/* Handles change_map / chg_map_second_house_sel setup and clears the handled runtime flags. */
void dispatch_town_transition(void)
{
    u16 runtime_flags;
    GameState *game;

    reset_callback_list(&town_callbacks_before_sound);
    reset_callback_list(&town_callbacks_after_sound);
    initialize_circular_list_head();
    init_town_motion_list();
    clear_town_item_respawn_queue();
    map_runtime_state.loaded_descriptor = 0;
    obj_disp23_cancel_sw_set(0);

    runtime_flags = runtime_dispatch_state.entry_flags;
    if (runtime_flags & TOWN_ENTRY_DEFEATED) {
        set_dungeon_exit_flags(0);
        reset_town_items();
        chg_map_second_house_sel();
        reserve_twch_load(1);
        reserve_tw_mon_load(TOWN_LOAD_BASE);
        file_load_com(&town_scene_resource);
    } else if (runtime_flags & TOWN_ENTRY_FROM_DUNGEON) {
        set_dungeon_exit_flags(1);
        refresh_items_and_bank_dungeon_money();
        if ((test_resident_bitmap_bit(F_veld_kill) == 0) ||
            (test_resident_bitmap_bit(F_end_ending) != 0)) {
            change_map_by_home_rank_secondary();
        } else if (test_resident_bitmap_bit(F_end_ending_step0) == 0) {
            change_map_by_home_rank_tertiary();
        } else {
            chg_map_second_house_sel();
        }
        reserve_twch_load(1);
        reserve_tw_mon_load(TOWN_LOAD_BASE);
        file_load_com(&town_scene_resource);
    } else if (runtime_flags & TOWN_ENTRY_SECOND_HOUSE) {
        chg_map_second_house_sel();
        reserve_twch_load(1);
        reserve_tw_mon_load(TOWN_LOAD_BASE);
        file_load_com(&town_scene_resource);
    } else {
        game = GAME_STATE;
        if (runtime_flags & TOWN_ENTRY_SAVE_LOADED) {
            game->log.head.flags &= ~LOG_RESTORE;
            if (game->dungeon_exit_pending != 0) {
                set_dungeon_exit_flags(1);
                game->dungeon_exit_pending = 0;
                delete_items_and_reset_state();
                chg_map_second_house_sel();
            } else {
                change_map_by_home_rank();
            }
            reserve_twch_load(1);
            reserve_tw_mon_load(TOWN_LOAD_BASE);
            file_load_com(&town_scene_resource);
        } else {
            reset_money_and_view_defaults();
            game->familiar_slot_state[COLLAR_SLOT_RED] = COLLAR_AVAILABLE;
            load_building_slot_states();
            game->town_money = 0;
            change_map(&town_transition_map_descriptor);
            reserve_twch_load(0);
            reserve_tw_mon_load(TOWN_LOAD_IDLE);
        }
    }

    runtime_dispatch_state.entry_flags &= TOWN_ENTRY_KEEP_MAP_FLAGS;
    refresh_all_snapshots();
    load_resource_data();
    load_and_apply_town_building_tiles();
    town_sd_se_load_init();
}
