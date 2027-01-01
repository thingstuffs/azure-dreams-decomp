#include "shared/runtime_dispatch.h"
#include "shared/game_state.h"
#include "shared/action_log_codes.h"
#include "common.h"
#include "frontend/libcard.h"

#include "frontend/libcard/interfaces.h"
#include "engine/entity.h"
#include "engine/resource.h"
#include "frontend/libcard/resource.h"

/* Closes the card events, sets the session flags of the choice and requests the dungeon for a dungeon save, else the town. */
void card_boot_finish_slot_load_and_change_scene(CardSlotMenuState *menu) {
    /* The resident block base is held in one local across the two calls below. */
    GameState *gs = GAME_STATE;
    s16 session_flags;
    s32 scene_id;
    u16 state_flags;

    card_boot_close_events_and_resume_timer();
    session_flags = LOG_PLAYBACK;
    if (menu->selected_command == CARD_SLOT_COMMAND_LOAD) {
        session_flags = LOG_PLAYBACK | LOG_RESTORE;
    }
    state_flags = runtime_dispatch_state.entry_flags;
    gs->log.head.flags = session_flags;
    runtime_dispatch_state.entry_flags = state_flags | TOWN_ENTRY_SAVE_LOADED;
    card_boot_destroy_slot_selection_menu(NODE_HEADER(menu));
    save_or_restore_game_options();
    scene_id = SCENE_TOWN_ENTRY;
    if (gs->dungeon_save_marker != 0) {
        scene_id = SCENE_DUNGEON_RESUME;
    }
    request_scene_dispatch_state(scene_id);
}
