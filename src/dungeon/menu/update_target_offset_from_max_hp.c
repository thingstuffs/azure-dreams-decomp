#include "common.h"
#include "shared/record_ptrs.h"
#include "dungeon/menu.h"
#include "shared/menu_display.h"
#include "dungeon/menu/object_table_initialization_g00375.h"


/* Updates the target offset from the global byte when it differs from the record value. */
void update_target_offset_from_max_hp(DungeonMenuSetupBody *menu, MenuDisplayNode *node) {
    u8 current_value;

    current_value = primary_actor_record->creature.max_hp;
    if (current_value != menu->cached_max_hp) {
        MenuDisplayBlock *block = node->block;

        if (current_value < 0x80U) {
            block->fields.x = -current_value / 2 - 1;
        } else {
            block->fields.x = -0x40;
        }
    }
}
