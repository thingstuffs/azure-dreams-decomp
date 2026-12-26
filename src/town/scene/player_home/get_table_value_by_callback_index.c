#include "town/data.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"

// Returns the table value selected by the callback invoked with zero.
s32 get_table_value_by_callback_index(void)
{
    WordBlock12 valueTable = home_callback_values;
    TownServiceTable *callbackTable = town_scene_root->services;

    return valueTable.words[callbackTable->get_player_homerank(0)];
}
