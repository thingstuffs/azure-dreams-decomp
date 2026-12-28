#include "common.h"
#include "script_symbols.h"
#include "town/scene.h"
#include "town/scene/record_actions.h"
#include "town/player/script_flags.h"

s32 prepare_choice_and_mark_ending_step(SceneObjectSet *set, s32 index)
{
    set->choices.rows[index].spawn_entries = fill_spawn_records_and_adjust_callback();
    set_script_flag_bit(F_end_ending_step0);
    return 0;
}
