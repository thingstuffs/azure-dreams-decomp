#include "frontend/card/save_image.h"
#include "common.h"
#include "frontend/card.h"
#include "frontend/card/save_operation.h"
#include "main/data.h"
#include "shared/action_log_codes.h"
#include "shared/runtime_dispatch.h"
#include "frontend/card/server_imports.h"

/* Closes the card events, sets the session flags of the choice and requests scene state 5 for a dungeon save, else 4. */
void card_dev_start_loaded_game_scene(CardSaveOperationBody *menu) {
    s32 scene_id;
    s16 flags;

    card_dev_effect_mode = 2;
    card_dev_close_events();
    flags = LOG_PLAYBACK;
    if (menu->option_index == 0) {
        flags = LOG_PLAYBACK | LOG_RESTORE;
    }
    CARD_DEV_SAVE_WORK->session_flags = flags;
    scene_id = 4;
    if (CARD_DEV_SAVE_WORK->dungeon_save_marker != 0) {
        scene_id = SCENE_DUNGEON_RESUME;
    }
    card_server_request_scene_dispatch_state(scene_id);
}
