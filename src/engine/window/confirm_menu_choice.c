#include "shared/audio_commands.h"
#include "common.h"
#include "engine/message.h"
#include "engine/window/choice_info.h"
#include "engine/window.h"
#include "slus.h"

/* Saves the selected choice and enters state 0x11 with a new handler and flag 0x80 set. */
void confirm_menu_choice(WindowOverlayBody *overlay, ObjectPosition *position, SpriteFrameState *sprite) {
    overlay->message->choice_selection = overlay->cursor_state[WINDOW_CHOICE_CURSOR];
    overlay->countdown = 0x11;
    overlay->handler = &wait_menu_confirm_countdown;
    overlay->cursor_state[WINDOW_CHOICE_CURSOR] |= 0x80;
    SD_Call(AUDIO_MENU_CONFIRM);
}
