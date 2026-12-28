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
struct ObjectNodeHeader *create_selection_menu_with_saved_value(struct ObjectNodeHeader *unused_owner, s32 unused_argument) {
    int value = 0;
    if (saved_value_output_enabled != 0) {
        value = selection_menu_saved_value;
    }
    return create_selection_menu_object(value);
}


/* Update and fade the effect parts, then signal completion when the timer expires. */
void fade_effect_parts(MenuSelectionBody *effect, struct ObjectPosition *position, MenuDisplayNode *gauge)
{
    MenuDisplayBlock *part;

    gauge->vector->position.rotation_y -= 0x40;
    part = gauge->block;
    part->fields.depth += 0x20;
    part = gauge->block;
    part->fields.x -= 0x40;
    part = gauge->block;
    part->color.c.r = part->color.c.g = part->color.c.b = (part->color.c.b - 0x20);

    effect->fade_ticks--;
    if (effect->fade_ticks == -1) {
        u16 *flags;
        release_null_terminated_entries(effect->buffers);
        flags = &NODE_HEADER(effect)->flags;
        *flags |= NODE_REMOVE;
        object_removal_flags |= OBJECT_REMOVE_PENDING;
    }
}

extern s32 D_800814A0_abs __attribute__((section(".data")));
/* Saves the selected entry, starts the menu's fade out, destroys the attached menu and marks the owner for removal. */
void begin_selection_menu_teardown_and_fade(ObjectNodeHeader *object)
{
    MenuSelectionBody *state = NODE_BODY(object);
    s32 saved_value;
    ObjectNodeHeader *attachment;
    ObjectNodeHeader *child;
    if (object != 0) {
        state->fade_ticks = 2;
        saved_value = state->selected_entry;
        attachment = state->attachment;
        NODE_HEADER(state)->update_callback = fade_effect_parts;
        selection_menu_saved_value = saved_value;
        destroy_animated_selection_menu(attachment);
        child = state->owner;
        D_800814A0_abs |= OBJECT_REMOVE_PENDING;
        child->flags |= NODE_REMOVE;
        state->attachment = 0;
    }
}

/* Closes the menu at once: destroys the attached menu, saves the selected entry, frees the buffers and marks menu and
 * owner for removal. */
void destroy_selection_menu_and_release_owner(ObjectNodeHeader *object)
{
    MenuSelectionBody *state = NODE_BODY(object);
    s32 global_flags;
    u16 object_flags;

    destroy_animated_selection_menu(state->attachment);
    state->attachment = 0;
    selection_menu_saved_value = state->selected_entry;
    release_null_terminated_entries(state->buffers);
    state->owner->flags |= NODE_REMOVE;
    global_flags = object_flag_block.flags;
    object_flags = object->flags;
    /* BYTES: Storing through object_flag_block.flags changes the size of the menu teardown code. */
    *(s32 *)0x800814A0 = global_flags | OBJECT_REMOVE_PENDING;
    object->flags = object_flags | NODE_REMOVE;
}
