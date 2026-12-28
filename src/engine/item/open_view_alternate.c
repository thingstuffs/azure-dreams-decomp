#include "common.h"
#include "dungeon/system.h"
#include "engine/cd.h"
#include "engine/item.h"
#include "slus.h"

/* Runs the CD read for item views and waits for the CD queue, then opens the item's view in mode 3. */
struct ObjectNodeHeader *open_familiar_assignment_item_view(struct ObjectNodeHeader *owner, s32 item_index, struct DungeonItemEntry *item)
{
    submit_global_cd_command_six();
    drain_cd_command_queue();
    return allocate_item_without_data_override(owner, item_index, 3, item);
}
