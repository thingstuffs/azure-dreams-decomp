#include "frontend/card/save_image.h"
#include "common.h"
#include "frontend/card.h"
#include "frontend/card/save_operation.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"

/* Close the card events, record the choice from option_index and request scene state 5 for a dungeon save, else 4. */
void card_dev_start_loaded_game_scene(CardSaveOperationBody *menu) {
    s32 actionId;
    s16 state;

    card_dev_effect_mode = 2;
    card_dev_close_events();
    state = 1;
    if (menu->option_index == 0) {
        state = 3;
    }
    D_80011F48 = state;
    actionId = 4;
    if (CARD_DEV_SAVE_WORK->dungeon_save_marker != 0) {
        actionId = 5;
    }
    request_scene_dispatch_state_8003D548(actionId);
}
