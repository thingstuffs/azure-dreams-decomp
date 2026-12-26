#include "shared/audio_commands.h"
#include "common.h"

#include "engine/message.h"
#include "engine/window.h"
#include "engine/window/choice_info.h"
#include "slus.h"

/* Save the selected choice in the linked message window, install state 0x11 and its handler, and set flag 0x80. */
void confirm_list_menu_choice(WindowOverlayBody *overlay, ObjectPosition *position, SpriteFrameState *sprite) {
    overlay->message->choice_selection = overlay->head.child_state[WINDOW_CHOICE_CURSOR];
    overlay->countdown = 0x11;
    overlay->handler = &wait_menu_confirm_countdown;
    overlay->head.child_state[WINDOW_CHOICE_CURSOR] |= WINDOW_CURSOR_CONFIRMED;
    SD_Call(AUDIO_MENU_CONFIRM);
}
