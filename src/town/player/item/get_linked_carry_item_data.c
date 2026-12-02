#include "town/player/carry_item.h"
#include "town/player/record.h"
#include "town/player/item.h"

/* Return the linked record data when its type or data tag qualifies, or zero. */
void *get_linked_carry_item_data(TownPlayerRecord *record, struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite) {
    u8 *linked_record = record->carried_object;

    if (linked_record != 0) {
        s32 type = 4;

        if ((linked_record[0x14] == type) || (linked_record[0x4D] == 0xD)) {
            return linked_record + 0x4C;
        }
    }
    return 0;
}
