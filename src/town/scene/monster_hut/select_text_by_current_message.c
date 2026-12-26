#include "town/data.h"
#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene/dialogue.h"
#include "shared/town_root.h"

/* Selects a message based on the current message, callback result, and town state. */
u8 *select_text_by_current_message(void)
{
    u8 *message;

    message = town_scene_root->services->get_target_itemp(0);
    if (message != 0 && message[0] == 2 && message[1] == 0x13) {
        if (town_scene_root->services->sarch_koyaw_free(0) == -1) {
            if (town_scene_root->entry_index != 0x29) {
                return monster_hut_capacity_message;
            }
        }
        if (town_scene_root->entry_index == 0x25) {
            return monster_hut_capacity_message;
        }
    }
    return monster_hut_default_message;
}
