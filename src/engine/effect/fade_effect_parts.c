#include "common.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "engine/menu/selection_menu.h"
#include "engine/effect.h"
#include "engine/item.h"

extern s32 D_800814A0;

/* Update and fade the effect parts, then signal completion when the timer expires. */
void fade_effect_parts(MenuSelectionBody *effect, struct ObjectPosition *position, MenuDisplayNode *gauge)
{
    s32 ticks_left;
    u8 color;
    MenuDisplayBlock *part;

    /* BYTES: decrement the high halfword of the first vector word without loading or writing its low half. */
    ((u16 *)gauge->vector)[1] -= 0x40;
    part = gauge->block;
    part->fields.depth += 0x20;
    part = gauge->block;
    part->fields.x -= 0x40;
    part = gauge->block;
    color = part->color.b - 0x20;
    part->color.b = color;
    part->color.g = color;
    part->color.r = color;

    ticks_left = effect->fade_ticks - 1;
    effect->fade_ticks = ticks_left;
    if (ticks_left == -1) {
        u16 *flags;
        release_null_terminated_entries(effect->buffers);
        flags = &NODE_HEADER(effect)->flags;
        *flags |= NODE_REMOVE;
        D_800814A0 |= OBJECT_REMOVE_PENDING;
    }
}
