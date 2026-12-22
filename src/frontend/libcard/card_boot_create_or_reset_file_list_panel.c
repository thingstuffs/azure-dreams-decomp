#include "frontend/libcard/command_panel.h"
#include "frontend/libcard/slot_list.h"
#include "common.h"
#include "shared/object_node.h"
#include "engine/node.h"
#include "engine/scene.h"
#include "main/data.h"
#include "sdk/libc.h"
#include "slus.h"
#include "frontend/libcard/message.h"
#include "frontend/libcard.h"




/* Create or reset the shared object and initialize its work area. */
ObjectNodeHeader *card_boot_create_or_reset_file_list_panel(ObjectNodeHeader *parent, s32 selected_slot, s32 mode)
{
    ObjectNodeHeader *base;
    CardFileListPanel *work;

    base = card_rotated_grid_object;
    work = NODE_BODY(card_rotated_grid_object);
    if (find_active_list_node(base) == 0) {
        base = initialize_scene_object_in_buffer(0, base, 0x394);
        register_node(base, (s32 (*)())card_boot_render_panel_hierarchy);
    } else {
        func_80024EEC(base);
        base->flags &= ~NODE_REMOVE;
        bzero(work, 0xE30);
    }

    work->selected_slot = selected_slot;
    work->mode = mode;
    init_card_file_list_nodes(work, 0x15);
    base->sprite = &work->list_heading;
    work->list_heading.next = link_file_list_node_pointers(work->pointers);
    init_card_file_list_panel(work, parent);
    base->update_callback = 0;
    return base;
}
