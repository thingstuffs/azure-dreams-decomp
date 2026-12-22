#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_item_entries.h"
#include "dungeon/item.h"
#include "dungeon/item/message.h"
#include "dungeon/data.h"
#include "shared/actor_status_flags.h"
/* Applies eligible type-based adjustments before and after processing an entry. */
u8 *append_item_name_with_affixes(DungeonItemEntry *entry, u8 *value) {
    u8 pre_type;
    s32 post_type;
    u8 *pre_adjustment, *post_adjustment, *result;
    if (!(dungeon_actor_ring_anchor->flags1C & ACTOR_BLIND)) {
        pre_type = entry->kind;
        pre_adjustment = item_type_text_prefixes[pre_type];
        if (pre_adjustment && (pre_type != 15 || entry->subtype < 14)) {
            value = expand_text_control_codes(pre_adjustment, value);
        }
    }
    result = copy_selected_text_without_terminator(entry, value);
    if (!(dungeon_actor_ring_anchor->flags1C & ACTOR_BLIND)) {
        post_type = entry->kind;
        post_adjustment = item_type_text_suffixes[post_type];
        if (post_adjustment) {
            if (post_type == 15 && entry->subtype >= 14) {
                return result;
            }
            result = expand_text_control_codes(post_adjustment, result);
        }
    }
    return result;
}
