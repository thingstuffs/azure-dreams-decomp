#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"

// Returns the table value selected by the callback invoked with zero.
s32 get_table_value_by_callback_index(void)
{
    SceneCommandWords valueTable = D_80019158;
    TownServiceTable *callbackTable = town_scene_root->services;

    return valueTable.values[callbackTable->callback_2D4(0)];
}
