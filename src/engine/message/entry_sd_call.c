#include "common.h"

#include "engine/message.h"
#include "slus.h"
#include "shared/audio_commands.h"

// Dispatches nonzero modes with code 0xB4 or 0x74 and reports whether 0x74 was used.
s32 play_message_confirmation_sound(s32 mode)
{
    s32 result = 0;

    if (mode == 0) {
        return result;
    }

    if (mode == 1) {
        SD_Call(AUDIO_FADE_CD_FAST);
        return result;
    }

    SD_Call(AUDIO_STOP_CD);
    result = 1;
    return result;
}
