#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene.h"


/* Checks the carried item's kind and subtype. */
s32 check_callback_record_bytes(s32 expected_second, s32 expected_first) {
    const u8 *item_key;

    item_key = town_scene_root->services->callback_074(0);
    if (item_key == NULL) {
        return 0;
    } else {
        return item_key[1] == expected_second &&
               item_key[0] == expected_first;
    }
}
