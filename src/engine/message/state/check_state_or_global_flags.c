#include "common.h"
#include "shared/game_work.h"


#include "engine/script.h"
#include "engine/message.h"
#include "engine/message/state.h"
#include "shared/pad_state.h"


/* Returns 1 when skipping is disabled for the window or neither Circle nor Cross is held, else 0. */
s32 is_message_skip_inactive(MessageWindow *window)
{
    GameWork *game_work = &g_game_work;

    return window->skip_disabled != 0 || (game_work->controller.held & (PAD_CIRCLE | PAD_CROSS)) == 0;
}
