#include "common.h"
#include "dungeon/system.h"

#include "engine/cd.h"
#include "engine/item.h"
#include "slus.h"

/* Drains the CD queue, then creates the view of the item in mode 1 and returns its node. */
struct ObjectNodeHeader *open_non_familiar_item_view(struct ObjectNodeHeader *owner, s32 list_index,
                                                     struct DungeonItemEntry *item) {
    submit_global_cd_command_six();
    drain_cd_command_queue();
    return create_item_view_without_data_override(owner, list_index, ITEM_VIEW_MENU_ITEM, item);
}
