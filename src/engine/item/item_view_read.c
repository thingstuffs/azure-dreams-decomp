/* Reads the picture of an item from the disc for its view. */
#include "common.h"
#include "slus.h"
#include "slus/data.h"
#include "engine/cd_commands.h"
#include "dungeon/system.h"
#include "engine/scene/cd_owner_item_data.h"

/* Process the fixed global record with command six. */
void submit_global_cd_command_six(void)
{
    Control_CD(CdlReadN, &global_cd_command_six_payload, 0);
}

/*
 * Copies cd_load_item_entry, submits and drains the CD command queue, then allocates the item with
 * that copied data for its owner.
 */
void finish_cd_load_and_create_item_view(struct ObjectNodeHeader *owner)
{
    DungeonItemEntry local_copy = *cd_load_item_entry;
    submit_global_cd_command_six();
    drain_cd_command_queue();
    allocate_item_without_data_override(owner, 0, 0, &local_copy);
}

/* Submits CD command six using the global command state. */
void load_bin_nametwin(void)
{
    submit_global_cd_command_six();
}
