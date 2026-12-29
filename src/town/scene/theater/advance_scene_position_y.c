#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/town_root.h"


/* Add 0x20 to the linked object's 32-bit field at offset 8. */
void advance_scene_position_y(void)
{
    ScriptVariableBlock *position;
    position = town_scene_root->position;
    position->variables[TOWN_VAR_Y] += 0x20;
}
