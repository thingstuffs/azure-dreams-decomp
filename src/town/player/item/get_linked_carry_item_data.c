#include "town/player/carry_item.h"
#include "town/player/record.h"
#include "shared/town_object.h"
#include "town/player/item.h"

/* Return the linked record data when its type or data tag qualifies, or zero. */
DungeonItemEntry *get_linked_carry_item_data(TownPlayerRecord *record, struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite) {
    TownObjectRecord *linked_record = record->carried_object;

    if (linked_record != 0) {
        s32 type = 4;

        if ((linked_record->collider.head.mode == type) || (linked_record->item.kind == 0xD)) {
            return &linked_record->item;
        }
    }
    return 0;
}
