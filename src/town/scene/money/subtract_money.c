#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/money.h"



/* Subtracts an amount from the record's value at offset 0x2D5C. */
void subtract_money(s32 amount) {
    GameState *record;

    record = town_scene_root->town_state;
    record->town_money -= amount;
}
