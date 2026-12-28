#include "common.h"
#include "engine/cd.h"
#include "engine/item.h"
#include "engine/scene.h"
#include "engine/util.h"
#include "slus/data.h"

#include "dungeon/system.h"

/* Shuffles the item pointers of every category whose flags hold the bit of the present dungeon mode, with the random
 * numbers of the dungeon seed, and assigns the data blocks again. */
void shuffle_item_data_within_categories(void)
{
    s32 category_id;

    queue_mode_selected_resource_table();
    drain_cd_command_queue();
    save_or_restore_random_seed(1);
    restore_dungeon_random_seed(GAME_STATE->dungeon_seed);

    for (category_id = 0; category_id < 20; category_id++) {
        if ((itemCategoryTable[category_id].flags >> GAME_STATE->dungeon_mode_state) & 1) {
            shuffle_category_item_data(category_id);
        }
    }

    assign_item_category_data_blocks();
    save_or_restore_random_seed(0);
}
