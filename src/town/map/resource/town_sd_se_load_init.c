#include "common.h"
#include "town/map/resource.h"
#include "town/map/saved_sound_data.h"
#include "town/map/sound_selection_g00648.h"

/* town_sd_se_load_init: Set the saved and the pending town sounds to -1 and clear the music hold. */
void town_sd_se_load_init(void) {
    s16 *load_slots;
    TownPendingSound *pending;

    town_saved_sound[0] = -1;
    load_slots = town_saved_sound;
    load_slots[1] = -1;
    load_slots[2] = -1;
    load_slots[3] = -1;

    town_pending_sound.sound_effect_bank = -1;
    pending = &town_pending_sound;
    pending->sound_command = -1;
    pending->stream_index = -1;
    pending->sequence_command = -1;

    scene_music_hold = 0;
}
