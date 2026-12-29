#include "common.h"
#include "slus/audio_voice_data.h"
#include "engine/audio/slots.h"

/* Use the low byte as the voice count. Set and return it for 1 through 24, otherwise return 0xFF. */
int set_audio_entry_count(int voice_count) {
    voice_count &= 0xFF;
    if ((unsigned)voice_count >= 25)
        return 0xFF;
    if (voice_count == 0)
        return 0xFF;
    audio_voice_count = voice_count;
    return voice_count;
}
