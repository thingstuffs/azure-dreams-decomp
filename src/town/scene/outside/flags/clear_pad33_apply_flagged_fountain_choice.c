#include "script_symbols.h"
#include "town/player/script_flags.h"
#include "town/scene.h"

s32 clear_pad33_and_apply_flagged_fountain_choice(SceneObjectSet *set, s32 entry_index) {
    clear_script_flag_bit(Ftt_pad33);
    if (check_fountain_price_reached() != 0) {
        set_script_flag_bit(set->entry_flag);
    }
    return apply_choice_flag_if_entry_flagged(set, entry_index);
}
