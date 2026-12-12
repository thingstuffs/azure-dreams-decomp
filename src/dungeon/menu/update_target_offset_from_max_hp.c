#include "common.h"
#include "shared/record_ptrs.h"
#include "dungeon/menu.h"
#include "shared/item_menu.h"
#include "dungeon/menu/object_table_initialization_g00375.h"


/* Updates the target offset from the global byte when it differs from the record value. */
void update_target_offset_from_max_hp(DungeonMenuSetupBody *record, ItemMenuPart *owner) {
    u8 current_value;

    current_value = primary_actor_record->max_hp;
    if (current_value != record->cached_max_hp) {
        s16 *target;

        target = *((void **)owner + 1);
        if (current_value < 0x80U) {
            target[4] = -(s32)current_value / 2 - 1;
        } else {
            target[4] = -0x40;
        }
    }
}
