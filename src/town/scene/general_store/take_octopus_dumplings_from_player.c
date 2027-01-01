#include "shared/item_ids.h"
#include "modules/town_ovl_3ef1c8.h"
#include "town/scene.h"

void take_octopus_dumplings_from_player(void) {
    s32 lookup_result;

    if (is_held_item(ITEM_KIND_TOWN_ITEM, ITEM_OCTOPUS_DUMPLINGS) != 0) {
        town_scene_root->services->plt_carry_item_del_ext(0);
        return;
    }
    lookup_result = find_carried_item_index(ITEM_KIND_TOWN_ITEM, ITEM_OCTOPUS_DUMPLINGS);
    if (lookup_result != (-1)) {
        remove_carried_item_and_compact_list_b(lookup_result);
    }
}
