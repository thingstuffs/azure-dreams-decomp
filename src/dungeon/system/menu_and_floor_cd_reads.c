/* CD control command submission and spell-effect selector cache reset. */
#include "dungeon/system/menu_and_floor_cd_reads.h"
#include "dungeon/system.h"
#include "engine/cd_commands.h"
#include "dungeon/actor/spell_effect_cache_data.h"

/* Starts a CD read with spell_cache_reset_cd_parameters and invalidates spell_effect_selector_cache. */
void read_cd_and_reset_spell_selector(void) {
    Control_CD(CdlReadN, &spell_cache_reset_cd_parameters, NULL);
    spell_effect_selector_cache = SPELL_CACHE_INVALID;
}

/* Starts the CD read that fusion_read_descriptor describes. */
void submit_control_command_six(void) {
    Control_CD(CdlReadN, &fusion_read_descriptor, NULL);
}

/* Queue a CD read from the indexed eight-byte floor callback module descriptor and wait for the CD queue to empty. */
void load_floor_callback_module(s32 entry_index) {
    Control_CD(CdlReadN, &item_module_read_descriptors[(s16)entry_index], NULL);
    drain_cd_command_queue();
}
