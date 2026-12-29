#include "common.h"
#include "town/map/resource.h"
#include "town/map/saved_sound_data.h"
#include "town/map/sound_selection_g00648.h"

/* town_sd_se_load_init: Set the saved and the pending town sounds to -1 and clear the music hold. */
void town_sd_se_load_init(void) {
    s16 *load_slots;
    TownPendingSound *pending;

    town_saved_sound[TOWN_SOUND_BANK] = TOWN_SOUND_UNSET;
    load_slots = town_saved_sound;
    load_slots[TOWN_SOUND_COMMAND] = TOWN_SOUND_UNSET;
    load_slots[TOWN_SOUND_STREAM] = TOWN_SOUND_UNSET;
    load_slots[TOWN_SOUND_SEQUENCE] = TOWN_SOUND_UNSET;

    town_pending_sound.sound_effect_bank = TOWN_SOUND_UNSET;
    pending = &town_pending_sound;
    pending->sound_command = TOWN_SOUND_UNSET;
    pending->stream_index = TOWN_SOUND_UNSET;
    pending->sequence_command = TOWN_SOUND_UNSET;

    scene_music_hold = SCENE_MUSIC_FREE;
}
