#include "common.h"
#include "town/map/resource.h"
#include "town/map/sound_selection_g00648.h"

/* town_sdall_reserve: reserve the four town sound effect and sequence values. */
void town_sdall_reserve(s16 effect_bank, s16 sound_command, s16 stream_index, s16 sequence_command) {
    TownPendingSound *reserved_sound;

    town_pending_sound.sound_effect_bank = effect_bank;
    reserved_sound = &town_pending_sound;
    reserved_sound->sound_command = sound_command;
    reserved_sound->stream_index = stream_index;
    reserved_sound->sequence_command = sequence_command;
}
