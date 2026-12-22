#include "common.h"
#include "shared/game_work.h"


#include "engine/script.h"
#include "engine/message.h"
#include "engine/message/state.h"
#include "shared/pad_state.h"


/* Returns whether the state flag is set or global flag bits 0x60 are clear. */
s32 check_state_or_global_flags(MessageWindow *window)
{
    GameWork *global = &g_game_work;

    return window->skip_disabled != 0 || (global->buttons & (PAD_CIRCLE | PAD_CROSS)) == 0;
}
