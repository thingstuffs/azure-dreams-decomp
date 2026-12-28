#include "shared/runtime_dispatch.h"
#include "shared/game_state.h"
#include "common.h"
#include "frontend/libcard.h"

#include "frontend/libcard/interfaces.h"
#include "engine/entity.h"
#include "engine/resource.h"
#include "frontend/libcard/resource.h"

/* Selects object and global modes, sets the shared state flag, and runs updates. */
void card_boot_finish_slot_load_and_change_scene(CardSlotMenuState *menu) {
    /* The resident block base is held in one local across the two calls below. */
    GameState *gs = GAME_STATE;
    s16 object_mode;
    s32 global_mode;
    u16 state_flags;

    card_boot_close_events_and_resume_timer();
    object_mode = 1;
    if (menu->selected_command == 0) {
        object_mode = 3;
    }
    state_flags = runtime_dispatch_state.entry_flags;
    gs->log.head.flags = object_mode;
    runtime_dispatch_state.entry_flags = state_flags | TOWN_ENTRY_SAVE_LOADED;
    card_boot_destroy_slot_selection_menu(NODE_HEADER(menu));
    save_or_restore_game_options();
    global_mode = SCENE_TOWN_ENTRY;
    if (gs->dungeon_save_marker != 0) {
        global_mode = SCENE_DUNGEON_RESUME;
    }
    request_scene_dispatch_state(global_mode);
}
