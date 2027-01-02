#include "dungeon/system/menu_and_floor_cd_reads.h"
#include "common.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/actor/spell_effect_cache_data.h"

/* Stores -1 in spell_effect_selector_cache so the selection must be refreshed. */
void invalidate_spell_effect_selection(void) {
    spell_effect_selector_cache = SPELL_CACHE_INVALID;
}
