#include "sdk/libc.h"
#include "shared/game_state.h"
#include "shared/runtime_dispatch.h"
#include "common.h"
#include "dungeon/item.h"
#include "dungeon/menu.h"
#include "dungeon/menu/state.h"
#include "engine/menu.h"
#include "dungeon/item_view/name_text_editor.h"
#include "shared/monster_ids.h"
#include "shared/item_ids.h"

/* Closes an item view and releases its children and panels; a text entered for Kewne is saved as Kewne's name. */
void release_item_view_children(ItemViewBody *view) {
    s32 species;

    close_item_window(view->children[ITEM_VIEW_WINDOW]);
    retire_menu_object(view->children[ITEM_VIEW_MENU]);
    remove_selection_child_object(view->children[ITEM_VIEW_SELECTION]);
    mark_animated_menu_panel_for_removal(view->panels[0], 0);
    mark_animated_menu_panel_for_removal(view->panels[1], 0);
    mark_animated_menu_panel_for_removal(view->panels[2], 0);
    if (runtime_dispatch_state.mode != SCENE_CATEGORY_TOWN) {
        set_menu_display_flag_unless_switched_off();
    }
    if (view->item_category == ITEM_KIND_FAMILIAR) {
        species = view->item_index;
        if (species == MONSTER_KEWNE || species == MONSTER_KEWNE_FIRST_VISIT) {
            strcpy(GAME_STATE->kewne_name, view->item_text);
        }
    }
}
