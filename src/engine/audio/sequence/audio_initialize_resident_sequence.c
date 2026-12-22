#include "common.h"
#include "engine/audio/sequence.h"
#include "engine/audio/data.h"
#include "slus/data.h"

/* extern/typedef decls */

/* Sets the byte table base and bound, initializes two subsystems, and marks them active. */
void audio_initialize_resident_sequence(void)
{
    audio_sequence_data_base = (u8 *)0x80080000;
    audio_sequence_stream_limit = 0xC000;
    audio_reset_all_voices();
    initialize_audio_sequence_tracks();
    audio_sequence_active[0] = 1;
}
