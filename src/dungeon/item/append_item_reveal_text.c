#include "shared/actor_status_flags.h"
#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"
#include "engine/item.h"
#include "dungeon/item/message.h"
#include "dungeon/item.h"

#include "shared/dungeon_floor.h"
#include "shared/object_node.h"

#include "dungeon/actor/effect.h"

/* Processes an eligible object in two stages and returns the resulting value. */
u8 *append_item_reveal_text(DungeonItemEntry *item, u8 *input_value) {
    u8 *result = input_value;

    if (!(dungeon_actor_ring_anchor->flags1C & ACTOR_BLIND)) {
        if ((item->flags & ITEM_UNIDENTIFIED) || get_item_category_flags(item)) {
            result = expand_text_control_codes(
                item_reveal_middle_text,
                append_item_name_with_value(item, write_text_byte_and_advance(SCRIPT_OP_NEW_LINE, result)));
            item->flags &= ~ITEM_UNIDENTIFIED;
            unmark_selected_item(item);
            result = expand_text_control_codes(
                item_reveal_closing_text,
                append_item_name_with_value(item, result));
            unmark_selected_item(item);
        }
    }

    return result;
}
