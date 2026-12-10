#include "shared/audio_commands.h"
#include "common.h"

#include "engine/message.h"
#include "engine/window.h"
#include "engine/window/choice_info.h"
#include "slus.h"

/* Save the selected choice in the linked message window, install state 0x11 and its handler, and set flag 0x80. */
void confirm_list_menu_choice(WindowOverlayBody *object, void *unused_arg1, void *unused_arg2) {
    object->message->choice_selection = object->cursor_index;
    object->countdown = 0x11;
    object->handler = &wait_menu_confirm_countdown;
    object->cursor_index = (u8) (object->cursor_index | 0x80);
    SD_Call(AUDIO_MENU_CONFIRM);
}
