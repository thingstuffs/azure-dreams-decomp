#include "engine/window.h"
#include "shared/object_node_flags.h"
#include "shared/object_node.h"
#include "shared/runtime_dispatch.h"
#include "common.h"
#include "shared/object_flags.h"
#include "m2c_compat.h"
#include "dungeon/menu/state.h"
#include "dungeon/system.h"
#include "dungeon/item.h"
#include "dungeon/menu.h"
#include "dungeon/data.h"

typedef struct S_80025198_3 {
    u8 pad_00[0x4];
    s32 unk_04;
    s32 unk_08;
} S_80025198_3;

typedef struct S_80025198_5 {
    u8 pad_00[0x14A0];
    s32 unk_14A0;
} S_80025198_5;

/* Allocate and initialize an object, cleaning up if any required resource is missing. */
void *allocate_item_object(s32 value_00, s32 value_10, s32 value_18, void *descriptor, s32 setup_arg) {
    s32 *display_ids;
    s32 resource_index;
    ItemViewDescriptor *descriptor_data;
    ItemViewBody *state;
    s32 *globals_base;
    ObjectNodeHeader *object;

    object = allocate_flagged_object_node(0);
    if (object != NULL) {
        descriptor_data = (ItemViewDescriptor *)descriptor;
        state = NODE_BODY(object);
        state->view_context = value_00;
        state->callback_context = value_10;
        state->item_category = (s32) descriptor_data->category;
        state->view_mode = value_18;
        state->item_index = (s32) descriptor_data->index;
        set_item_data_from_lookup(state, descriptor_data, (char *)(unsigned long)setup_arg);
        (object->update_callback) = 0;
        if (runtime_dispatch_state.mode != 1) {
            clear_dungeon_menu_flag();
        }
        display_ids = &item_panel_display_ids;
        state->panels[0] = create_animated_menu_panel(8, 0xEC, 0x64, 0xEC, 0x64, 0x50, 1, item_panel_display_ids);
        state->panels[1] = create_animated_menu_panel(4, 0xEC, 0x64, 0xEC, 0x74, 0x50, 1,
            ((S_80025198_3 *)display_ids)->unk_04);
        state->panels[2] = create_animated_menu_panel(0x10, 0xEC, 0x64, 0xEC, 0x84, 0x50, 1,
            ((S_80025198_3 *)display_ids)->unk_08);
        state->children[ITEM_VIEW_WINDOW] = (ObjectNodeHeader *)create_item_window((s32)(unsigned long)object, state->item_category,
            (s32)(unsigned long)state->item_text);
        state->children[ITEM_VIEW_MENU] = create_menu_child_object((s32)(unsigned long)object, state->item_category);
        state->children[ITEM_VIEW_SELECTION] = create_selection_child_object(object, state->item_category,
            (s32)(unsigned long)state->item_text);
        globals_base = (s32 *) 0x80080000;
        for (resource_index = 0; resource_index < ITEM_VIEW_CHILD_COUNT; resource_index++) {
            if (state->children[resource_index] == NULL) {
                release_entity_children(state);
                NODE_HEADER(state)->flags = (u16) (NODE_HEADER(state)->flags | NODE_REMOVE);
                object = NULL;
                ((S_80025198_5 *)globals_base)->unk_14A0 |= 0x8000;
                break;
            }
        }
    }
    return object;
}
