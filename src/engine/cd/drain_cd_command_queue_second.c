#include "common.h"
#include "engine/cd.h"
#include "slus.h"

#include "dungeon/system.h"
#include "shared/dungeon_item_entries.h"

extern DungeonItemEntry cd_load_owner_item_id[];

/*
 * Copies cd_load_owner_item_id, submits and drains the CD command queue, then allocates the target item with
 * that copied data.
 */
void finish_cd_load_and_initialize_target(void *target)
{
    DungeonItemEntry local_copy = *cd_load_owner_item_id;
    submit_global_cd_command_six();
    drain_cd_command_queue();
    allocate_item_without_data_override(target, 0, 0, &local_copy);
}
