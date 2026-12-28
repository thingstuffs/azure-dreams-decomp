#include "script_symbols.h"
#include "town/player/script_flags.h"
#include "town/scene/position_entries.h"
#include "town/scene.h"

void *mark_sbs18_pad05_and_get_choice_response(SceneObjectSet *set, s32 type, s32 context_value)
{
    set_script_flag_bit(F_sbs18_pad05);
    return update_entry_flags_and_get_response(sbs18_choice_position_entries, sbs18_choice_position_flags, set, context_value);
}
