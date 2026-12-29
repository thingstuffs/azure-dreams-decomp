#include "common.h"
#include "shared/entity.h"
#include "sdk/libc.h"
#include "town/shop.h"
#include "shared/item_ids.h"

/* Fill up to three output slots from source entries and clear unused slots. */
void fill_actor_ability_and_item_slots(ActorRecord *actor, ItemMenuPart **output) {
    DungeonItemEntry *entries[3];
    s32 index;
    s32 slot_count = 0;
    s32 used;
    s32 has_room;

    for (index = 0; index < 3; index++) {
        if (actor->creature.abilities[index].id != 0) {
            populate_spell_display_row(&actor->creature.abilities[index], output, slot_count);
            slot_count++;
        }
    }
    bzero(entries, sizeof(entries));
    collect_selected_record_values(entries, actor);
    index = 0;
    has_room = slot_count < 3;
    used = slot_count;
    if (has_room) {
        do {
            if (entries[index] != 0) {
                populate_display_row(entries[index], output, slot_count);
                slot_count++;
            }
            index++;
        } while (index + used < 3);
    }
    if (slot_count < 3 && actor->creature.carried_item.kind != ITEM_KIND_NONE) {
        populate_display_row(&actor->creature.carried_item, output, slot_count);
        slot_count++;
    }
    for (index = slot_count; index < 3; index++) {
        output[index + 14]->handler = 0;
    }
}
