/* Selection-menu teardown and saved-value submission through shared output state. */
#include "engine/effect.h"
#include "common.h"
#include "engine/item.h"
#include "engine/menu/selection_menu.h"
#include "engine/runtime.h"
#include "engine/scene.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/object_node_flags.h"
#include "slus.h"

static s32 saved_value_output_enabled = 1;
static s32 selection_menu_saved_value = 0;

/* Pass the saved value when enabled, or zero otherwise. */
struct ObjectNodeHeader *create_selection_menu_with_saved_value(struct ObjectNodeHeader *unused_owner,
                                                                s32 unused_argument) {
    int selection = 0;
    if (saved_value_output_enabled != 0) {
        selection = selection_menu_saved_value;
    }
    return create_selection_menu_object(selection);
}

/* Turn, shift and dim the selection menu's display; mark its buffers and node for removal when the timer expires. */
void update_selection_menu_fade_out(MenuSelectionBody *effect, struct ObjectPosition *position,
                                    MenuDisplayNode *gauge) {
    MenuDisplayBlock *part;

    gauge->vector->position.rotation_y -= 0x40;
    part = gauge->block;
    part->fields.depth += 32;
    part = gauge->block;
    part->fields.x -= 64;
    part = gauge->block;
    part->fields.color.c.r = part->fields.color.c.g = part->fields.color.c.b = (part->fields.color.c.b - 0x20);

    effect->fade_ticks--;
    if (effect->fade_ticks == -1) {
        release_null_terminated_entries(effect->buffers);
        NODE_SET_REMOVE(effect);
        object_removal_flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Saves the selected entry, starts the menu's fade out, destroys the attached menu and marks the owner for removal. */
void begin_selection_menu_teardown_and_fade(ObjectNodeHeader *object) {
    MenuSelectionBody *menu = NODE_BODY(object);
    s32 saved_selection;
    ObjectNodeHeader *attachment;
    ObjectNodeHeader *owner;
    if (object != NULL) {
        menu->fade_ticks = 2;
        saved_selection = menu->selected_entry;
        attachment = menu->attachment;
        NODE_HEADER(menu)->update_callback = update_selection_menu_fade_out;
        selection_menu_saved_value = saved_selection;
        remove_animated_selection_menu(attachment);
        owner = menu->owner;
        object_removal_flags |= OBJECT_REMOVE_PENDING;
        owner->flags |= NODE_REMOVE;
        menu->attachment = NULL;
    }
}

/* Closes the menu at once: destroys the attached menu, saves the selected entry, frees the buffers and marks menu and
 * owner for removal. */
void remove_selection_menu_and_owner(ObjectNodeHeader *object) {
    MenuSelectionBody *menu = NODE_BODY(object);
    s32 global_flags;
    u16 object_flags;

    remove_animated_selection_menu(menu->attachment);
    menu->attachment = NULL;
    selection_menu_saved_value = menu->selected_entry;
    release_null_terminated_entries(menu->buffers);
    menu->owner->flags |= NODE_REMOVE;
    global_flags = object_flag_block.flags;
    object_flags = object->flags;
    /* BYTES: Storing through object_flag_block.flags changes the size of the menu teardown code. */
    *(s32 *)0x800814A0 = global_flags | OBJECT_REMOVE_PENDING;
    object->flags = object_flags | NODE_REMOVE;
}
