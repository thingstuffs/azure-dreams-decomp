#include "common.h"
#include "m2c_compat.h"
#include "town/map/resource.h"
#include "town/map/sound_selection_g00648.h"

/* town_sdall_reserve: reserve the four town sound effect and sequence values. */
void town_sdall_reserve(s16 effect_id, s16 sound_id, s16 sequence_effect, s16 sequence_id) {
    TownPendingSound *reserved_sound;

    town_pending_sound.sound_effect_bank = effect_id;
    reserved_sound = &town_pending_sound;
    reserved_sound->sound_command = sound_id;
    reserved_sound->stream_index = sequence_effect;
    reserved_sound->sequence_command = sequence_id;
}
