#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/town_root.h"
#include "town/scene/service.h"

/* Takes the town item away that the player carries. */
void run_service_callback_0x78(void) {
    town_scene_root->services->plt_carry_item_del_ext(0);
}
