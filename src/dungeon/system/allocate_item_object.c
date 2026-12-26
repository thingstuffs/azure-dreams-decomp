#include "engine/window.h"
#include "shared/object_node_flags.h"
#include "shared/object_node.h"
#include "shared/runtime_dispatch.h"
#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/menu/state.h"
#include "shared/dungeon_item_entries.h"
#include "dungeon/system.h"
#include "dungeon/item.h"
#include "dungeon/menu.h"
#include "dungeon/data.h"

/* Allocate and initialize an object, cleaning up if any required resource is missing. */
void *allocate_item_object(ObjectNodeHeader *owner, s32 callback_context, s32 view_mode, DungeonItemEntry *item, char *item_text) {
    s32 resource_index;
    ItemViewBody *state;
    ObjectNodeHeader *object;

    object = allocate_flagged_object_node(0);
    if (object != NULL) {
        state = NODE_BODY(object);
        state->owner = owner;
        state->callback_context = callback_context;
        state->item_category = item->kind;
        state->view_mode = view_mode;
        state->item_index = item->subtype;
        set_item_data_from_lookup(state, item, item_text);
        object->update_callback = 0;
        if (runtime_dispatch_state.mode != SCENE_CATEGORY_TOWN) {
            clear_dungeon_menu_flag();
        }
        state->panels[0] = create_animated_menu_panel(8, 0xEC, 0x64, 0xEC, 0x64, 0x50, 1, item_panel_display_ids[0]);
        state->panels[1] = create_animated_menu_panel(4, 0xEC, 0x64, 0xEC, 0x74, 0x50, 1, item_panel_display_ids[1]);
        state->panels[2] = create_animated_menu_panel(0x10, 0xEC, 0x64, 0xEC, 0x84, 0x50, 1, item_panel_display_ids[2]);
        state->children[ITEM_VIEW_WINDOW] = create_item_window(object, state->item_category, state->item_text);
        state->children[ITEM_VIEW_MENU] = create_menu_child_object(object, state->item_category);
        state->children[ITEM_VIEW_SELECTION] = create_selection_child_object(object, state->item_category, state->item_text);
        for (resource_index = 0; resource_index < ITEM_VIEW_CHILD_COUNT; resource_index++) {
            if (state->children[resource_index] == NULL) {
                release_entity_children(state);
                NODE_HEADER(state)->flags |= NODE_REMOVE;
                object = NULL;
                object_flag_block.flags |= OBJECT_REMOVE_PENDING;
                break;
            }
        }
    }
    return object;
}
