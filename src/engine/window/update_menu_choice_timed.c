#include "common.h"
#include "shared/game_work.h"
#include "engine/message.h"
#include "engine/window.h"
#include "engine/window/choice_info.h"
#include "shared/pad_state.h"

/* Count down a timed choice: on expiry record choice_count and remove the cursor; else Circle picks the last entry,
 * Cross the first. */
void update_menu_choice_timed(WindowOverlayBody *overlay) {
    GameWork *game_work;

    game_work = &g_game_work;
    overlay->countdown--;
    if (overlay->countdown <= 0) {
        overlay->head.child_state[WINDOW_CHOICE_CURSOR] = WINDOW_PART_REMOVE;
        overlay->head.finished[WINDOW_CHOICE_CURSOR] = WINDOW_CHILD_PENDING;
        overlay->message->choice_selection = overlay->message->choice_count;
        overlay->handler = request_advance_after_choice_cursor_removal;
    } else {
        if ((game_work->controller.pressed) & PAD_CIRCLE) {
            overlay->head.child_state[WINDOW_CHOICE_CURSOR] = overlay->message->choice_count - 1;
            confirm_timed_menu_choice(overlay);
        } else if ((game_work->controller.pressed) & PAD_CROSS) {
            overlay->head.child_state[WINDOW_CHOICE_CURSOR] = 0;
            confirm_timed_menu_choice(overlay);
        }
    }
}
