#include "shared/audio_commands.h"
#include "common.h"

#include "engine/message.h"
#include "engine/window.h"
#include "engine/window/choice_info.h"
#include "slus.h"

/* Save the choice in the message window, mark the cursor confirmed, play the confirm sound and start a 17-tick wait. */
void confirm_timed_menu_choice(WindowOverlayBody *overlay) {
    overlay->message->choice_selection = overlay->head.child_state[WINDOW_CHOICE_CURSOR];
    overlay->countdown = 0x11;
    overlay->handler = &wait_menu_confirm_countdown;
    overlay->head.child_state[WINDOW_CHOICE_CURSOR] |= WINDOW_CURSOR_CONFIRMED;
    SD_Call(AUDIO_MENU_CONFIRM);
}
