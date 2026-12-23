/* CD control command submission and spell-effect selector cache reset. */
#include "dungeon/system/submit_control_and_reset_status.h"
#include "dungeon/system.h"
#include "engine/cd_commands.h"
#include "dungeon/actor/spell_effect_cache_data.h"


/* Submits D_800DF3DC as CD task 6 and invalidates spell_effect_selector_cache. */
void submit_control_and_reset_status(void) {
    Control_CD(CdlReadN, &spell_cache_reset_cd_parameters, 0);
    spell_effect_selector_cache = -1;
}

/* Passes D_800DF3E4 to Control_CD with selector 6 and a zero final argument. */
void submit_control_command_six(void) {
    Control_CD(CdlReadN, &control_command_six_parameters, 0);
}

/* Submit the indexed eight-byte entry and finalize the operation. */
void load_indexed_item_module(s32 entry_index) {
    Control_CD(CdlReadN, ((entry_index << 0x10) >> 0xD) + item_module_read_descriptors, 0);
    drain_cd_command_queue();
}
