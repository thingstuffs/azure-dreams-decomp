#include "common.h"
#include "engine/audio.h"
#include "slus/data.h"

#include "shared/sound_stream_resource.h"
#include "shared/audio_commands.h"

/* Stops the sequence, then builds the sequence pointers of the primary (0x21) or the secondary (0x22) stream
 * marker table. */
void select_marker_table(u16 marker_code) {
    u8 marker_type = marker_code & 0xFF;

    handle_sequence_control_code(AUDIO_STOP_SEQUENCE);

    switch (marker_type) {
    case AUDIO_SELECT_PRIMARY_MARKERS:
        sound_stream_marker_index[0] = 0;
        build_sequence_pointer_table(&sound_stream_primary_marker_address, 0);
        break;
    case AUDIO_SELECT_SECONDARY_MARKERS:
        sound_stream_marker_index[0] = 1;
        build_sequence_pointer_table(&sound_stream_secondary_marker_address, 1);
        break;
    }
}
