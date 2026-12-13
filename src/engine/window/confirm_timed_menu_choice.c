#include "shared/audio_commands.h"
#include "common.h"

#include "engine/message.h"
#include "engine/window.h"
#include "engine/window/choice_info.h"
#include "slus.h"

/* Save the selected choice in the linked message window and initialize state 0x11. */
void confirm_timed_menu_choice(WindowOverlayBody *object) {
    object->message->choice_selection = object->cursor_state[WINDOW_CHOICE_CURSOR];
    object->countdown = 0x11;
    object->handler = &wait_menu_confirm_countdown;
    object->cursor_state[WINDOW_CHOICE_CURSOR] = (u8) (object->cursor_state[WINDOW_CHOICE_CURSOR] | 0x80);
    SD_Call(AUDIO_MENU_CONFIRM);
}
