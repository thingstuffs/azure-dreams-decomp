#include "dungeon/system/submit_control_and_reset_status.h"
#include "shared/audio_commands.h"
#include "common.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/system.h"
#include "dungeon/actor/spell_effect_cache_data.h"

/* Requests AUDIO_FADE_CD_FAST and invalidates spell_effect_selector_cache with -1. */
void fade_cd_and_reset_spell_selector(void)
{
    play_sound_if_enabled(AUDIO_FADE_CD_FAST);
    spell_effect_selector_cache = SPELL_CACHE_INVALID;
}
