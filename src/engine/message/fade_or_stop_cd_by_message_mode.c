#include "common.h"

#include "engine/message.h"
#include "slus.h"
#include "shared/audio_commands.h"

// Does nothing for mode 0, fades the CD sound out fast for mode 1 and else stops it. Returns 1 only when it stopped
// it.
s32 fade_or_stop_cd_by_message_mode(s32 mode)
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
