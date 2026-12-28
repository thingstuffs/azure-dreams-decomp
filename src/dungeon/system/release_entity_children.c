#include "sdk/libc.h"
#include "shared/game_state.h"
#include "shared/runtime_dispatch.h"
#include "common.h"
#include "dungeon/item.h"
#include "dungeon/menu.h"
#include "dungeon/menu/state.h"
#include "engine/menu.h"
#include "dungeon/menu/selection.h"
#include "shared/monster_ids.h"

/* Closes an item view and releases its children and panels; a text entered for Kewne is saved as Kewne's name. */
void release_entity_children(ItemViewBody *entity) {
    s32 state;

    close_item_window(entity->children[ITEM_VIEW_WINDOW]);
    retire_menu_object(entity->children[ITEM_VIEW_MENU]);
    remove_selection_child_object(entity->children[ITEM_VIEW_SELECTION]);
    flag_object_and_release_inner(entity->panels[0], 0);
    flag_object_and_release_inner(entity->panels[1], 0);
    flag_object_and_release_inner(entity->panels[2], 0);
    if (runtime_dispatch_state.mode != SCENE_CATEGORY_TOWN) {
        set_menu_display_flag_unless_switched_off();
    }
    if (entity->item_category == 0x13) {
        state = entity->item_index;
        if (state == MONSTER_KEWNE || state == MONSTER_KEWNE_FIRST_VISIT) {
            strcpy(GAME_STATE->kewne_name, entity->item_text);
        }
    }
}
