#include "shared/item_ids.h"
#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene.h"
#include "town/scene/flags.h"

#include "town/scene/record_actions.h"
#include "town/scene/hooks.h"

/* Sets the current entry's flag if the player carries Guru's Pot, then applies the choice; if that fails, clears
 * Ftt_pad78 and returns 0, else 1. */
s32 apply_choice_with_gurus_pot_check(SceneObjectSet *entry_context, s32 entry_index) {
    if (has_carried_item(ITEM_KIND_TOWN_ITEM, ITEM_GURUS_POT) != 0) {
        set_current_entry_script_flag();
    }

    if (apply_choice_flag_if_unblocked(entry_context, entry_index) == 0) {
        clear_script_flag_bit(Ftt_pad78);
        return 0;
    }

    return 1;
}
