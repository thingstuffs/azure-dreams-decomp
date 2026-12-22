#include "common.h"
#include "engine/cd.h"
#include "slus.h"

#include "dungeon/system.h"
#include "shared/dungeon_item_entries.h"

#include "engine/scene/cd_owner_item_data.h"

/*
 * Copies cd_load_owner_item_id, submits and drains the CD command queue, then allocates the item with
 * that copied data for its owner.
 */
void finish_cd_load_and_initialize_target(struct ObjectNodeHeader *owner)
{
    DungeonItemEntry local_copy = *cd_load_owner_item_id;
    submit_global_cd_command_six();
    drain_cd_command_queue();
    allocate_item_without_data_override(owner, 0, 0, &local_copy);
}
