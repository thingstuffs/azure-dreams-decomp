#include "common.h"
#include "m2c_compat.h"
#include "town/map/resource.h"
#include "town/map/sound_selection_g00648.h"

/* town_seq_reserve: reserve the town sequence pair. */
void town_seq_reserve(s16 sequence_effect, s16 sequence_id) {
    TownPendingSound *reserved_sound;

    reserved_sound = &town_pending_sound;
    reserved_sound->stream_index = sequence_effect;
    reserved_sound->sequence_command = sequence_id;
}
