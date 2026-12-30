#include "town/player/carry_item.h"
#include "town/player/record.h"
#include "shared/town_object.h"
#include "town/player/item.h"
#include "shared/item_ids.h"

/* Return the linked record data when its type or data tag qualifies, or zero. */
DungeonItemEntry *get_linked_carry_item_data(TownPlayerRecord *player, struct ObjectPosition *unused_position,
                                             struct SpriteFrameState *unused_sprite) {
    TownObjectRecord *linked_record = player->carried_object;

    if (linked_record != NULL) {
        s32 type = COLLIDER_ITEM;

        if ((linked_record->collider.head.mode == type) || (linked_record->item.kind == ITEM_KIND_TOWN_ITEM)) {
            return &linked_record->item;
        }
    }
    return NULL;
}
