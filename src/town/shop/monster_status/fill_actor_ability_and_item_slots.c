#include "common.h"
#include "shared/entity.h"
#include "sdk/libc.h"
#include "town/shop.h"
#include "shared/item_ids.h"
#include "shared/spell_ids.h"
#include "town/shop/object.h"

/* fill_actor_ability_and_item_slots shares rows among spells, equipment and a carried item. */
enum StatusDetailLimit {
    STATUS_DETAIL_ROWS = 3, /* Stop filling the panel when all its detail rows are in use */
};

/* Fill up to three rows with abilities first, then equipment and finally the carried item if space remains. Clear
 * only the icons for unused rows. */
void fill_actor_ability_and_item_slots(ActorRecord *actor, ItemMenuPart **output) {
    DungeonItemEntry *entries[STATUS_EQUIPMENT_CAPACITY];
    s32 index;
    s32 slot_count = 0;
    s32 spell_rows;
    s32 has_room;

    for (index = 0; index < ACTOR_ABILITY_COUNT; index++) {
        if (actor->creature.abilities[index].id != SPELL_NONE) {
            populate_spell_display_row(&actor->creature.abilities[index], output, slot_count);
            slot_count++;
        }
    }
    bzero(entries, sizeof(entries));
    collect_selected_record_values(entries, actor);
    index = 0;
    has_room = slot_count < STATUS_DETAIL_ROWS;
    spell_rows = slot_count;
    if (has_room) {
        do {
            if (entries[index] != 0) {
                populate_display_row(entries[index], output, slot_count);
                slot_count++;
            }
            index++;
        } while (index + spell_rows < STATUS_DETAIL_ROWS);
    }
    if (slot_count < STATUS_DETAIL_ROWS && actor->creature.carried_item.kind != ITEM_KIND_NONE) {
        populate_display_row(&actor->creature.carried_item, output, slot_count);
        slot_count++;
    }
    for (index = slot_count; index < STATUS_DETAIL_ROWS; index++) {
        output[index + MONSTER_PANEL_DETAIL_ICON_BASE]->handler = 0;
    }
}
