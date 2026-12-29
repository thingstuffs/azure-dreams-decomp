#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/slots.h"

/* Sets how many of the 24 voices the sound driver uses, 1 to 24; any other count is refused with 0xFF. */
int set_audio_entry_count(int voice_count) {
    voice_count &= 0xFF;
    if ((unsigned)voice_count >= 25)
        return 0xFF;
    if (voice_count == 0)
        return 0xFF;
    audio_voice_count = voice_count;
    return voice_count;
}
