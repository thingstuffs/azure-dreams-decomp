#include "common.h"
#include "town/map/resource.h"
#include "town/map/sound_selection_g00648.h"

/* town_se_reserve: reserve the town sound effect pair. */
void town_se_reserve(s16 effect_bank, s16 sound_command) {
    town_pending_sound.sound_effect_bank = effect_bank;
    town_pending_sound.sound_command = sound_command;
}
