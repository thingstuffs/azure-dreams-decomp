#include "common.h"
#include "engine/audio.h"
#include "slus/data.h"

#include "shared/sound_stream_resource.h"

/*
 * Fires event 0x71 and selects the marker table and flag for types 0x21 and 0x22.
 *
 * Marker-table arrays: only their addresses are taken here (matching the sibling usage in
 * src/w_8004437C.c), never dereferenced.
 */
void select_marker_table(u16 marker_code) {
    u8 marker_type = marker_code & 0xFF;

    handle_sequence_control_code(0x71);

    switch (marker_type) {
    case 0x21:
        sound_stream_marker_index[0] = 0;
        build_record_pointer_table(sound_stream_primary_marker_address, 0);
        break;
    case 0x22:
        sound_stream_marker_index[0] = 1;
        build_record_pointer_table(sound_stream_secondary_marker_address, 1);
        break;
    }
}
