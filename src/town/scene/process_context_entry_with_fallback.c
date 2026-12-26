#include "shared/item_ids.h"
#include "script_symbols.h"
#include "common.h"
#include "town/player/script_flags.h"
#include "town/scene.h"
#include "town/scene/flags.h"

#include "town/scene/record_actions.h"
#include "town/scene/hooks.h"

/* Processes the selected context entry and applies a fallback value on failure. */
s32 process_context_entry_with_fallback(SceneObjectSet *entry_context, s32 entry_index)
{
    if (has_carried_item(ITEM_KIND_TOWN_ITEM, ITEM_GURUS_POT) != 0) {
        set_current_entry_script_flag();
    }

    if (apply_selected_entry_values(entry_context, entry_index) == 0) {
        clear_script_flag_bit(Ftt_pad78);
        return 0;
    }

    return 1;
}
