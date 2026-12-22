#include "dungeon/system/submit_control_and_reset_status.h"
#include "shared/audio_commands.h"
#include "common.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/system.h"
#include "dungeon/actor/spell_effect_cache_data.h"

/* Requests AUDIO_FADE_CD_FAST and invalidates spell_effect_selector_cache with -1. */
void play_transition_sound_and_reset_status(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3)
{
    play_sound_if_enabled(AUDIO_FADE_CD_FAST);
    spell_effect_selector_cache = -1;
}
