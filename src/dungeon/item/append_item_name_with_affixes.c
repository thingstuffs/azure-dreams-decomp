#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_item_entries.h"
#include "dungeon/item.h"
#include "dungeon/item/message.h"
#include "dungeon/data.h"
#include "shared/actor_status_flags.h"
#include "shared/item_ids.h"
/* Appends an item's name with its kind's prefix and suffix, left out while the player is blind and for swords from
 * the Hammer up. */
u8 *append_item_name_with_affixes(DungeonItemEntry *item, u8 *text) {
    u8 pre_type;
    s32 post_type;
    u8 *pre_adjustment, *post_adjustment, *result;
    if (!(dungeon_player_actor->creature.state_flags & ACTOR_BLIND)) {
        pre_type = item->kind;
        pre_adjustment = item_type_text_prefixes[pre_type];
        if (pre_adjustment && (pre_type != ITEM_KIND_SWORD || item->subtype < ITEM_HAMMER)) {
            text = expand_text_control_codes(pre_adjustment, text);
        }
    }
    result = copy_selected_text_without_terminator(item, text);
    if (!(dungeon_player_actor->creature.state_flags & ACTOR_BLIND)) {
        post_type = item->kind;
        post_adjustment = item_type_text_suffixes[post_type];
        if (post_adjustment) {
            if (post_type == ITEM_KIND_SWORD && item->subtype >= ITEM_HAMMER) {
                return result;
            }
            result = expand_text_control_codes(post_adjustment, result);
        }
    }
    return result;
}
