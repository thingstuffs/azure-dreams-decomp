#include "shared/audio_commands.h"
#include "common.h"
#include "engine/message.h"
#include "engine/window/choice_info.h"
#include "engine/window.h"
#include "slus.h"

/* Saves the selected choice and enters state 0x11 with a new handler and flag 0x80 set. */
void confirm_menu_choice(WindowOverlayBody *object, ObjectPosition *position, SpriteFrameState *sprite) {
    object->message->choice_selection = object->cursor_state[WINDOW_CHOICE_CURSOR];
    object->countdown = 0x11;
    object->handler = &wait_menu_confirm_countdown;
    object->cursor_state[WINDOW_CHOICE_CURSOR] = (u8) (object->cursor_state[WINDOW_CHOICE_CURSOR] | 0x80);
    SD_Call(AUDIO_MENU_CONFIRM);
}
