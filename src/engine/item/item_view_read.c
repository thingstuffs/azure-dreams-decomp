/* Reads the picture of an item from the disc for its view. */
#include "common.h"
#include "slus.h"
#include "slus/data.h"
#include "engine/cd_commands.h"
#include "dungeon/system.h"
#include "engine/scene/cd_owner_item_data.h"

/* Queue a CD read using the global item-view descriptor. */
void submit_global_cd_command_six(void) {
    Control_CD(CdlReadN, &global_cd_command_six_payload, NULL);
}

/* Copy cd_load_item_entry, queue the read, drain the CD queue and create the owner's view of the saved item. */
void finish_cd_load_and_create_item_view(struct ObjectNodeHeader *owner) {
    DungeonItemEntry saved_item = *cd_load_item_entry;
    submit_global_cd_command_six();
    drain_cd_command_queue();
    create_item_view_without_data_override(owner, 0, ITEM_VIEW_DEFAULT, &saved_item);
}

/* Submits CD command six using the global command state. */
void load_bin_nametwin(void) {
    submit_global_cd_command_six();
}
