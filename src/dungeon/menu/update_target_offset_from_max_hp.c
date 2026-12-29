#include "common.h"
#include "shared/record_ptrs.h"
#include "dungeon/menu.h"
#include "shared/menu_display.h"
#include "dungeon/menu/object_table_initialization_g00375.h"


/* When max HP changes, halve it, round down and add one. Cap the result at 64 and set x to its negative. */
void update_target_offset_from_max_hp(DungeonMenuSetupBody *menu, MenuDisplayNode *node) {
    u8 max_hp;

    max_hp = primary_actor_record->creature.max_hp;
    if (max_hp != menu->cached_max_hp) {
        MenuDisplayBlock *block = node->block;

        if (max_hp < 0x80U) {
            block->fields.x = -max_hp / 2 - 1;
        } else {
            block->fields.x = -0x40;
        }
    }
}
