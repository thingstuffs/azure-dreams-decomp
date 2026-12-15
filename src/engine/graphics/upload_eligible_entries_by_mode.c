#include "slus/owned_80047468.h"
#include "shared/runtime_dispatch.h"
#include "common.h"
#include "engine/graphics.h"
#include "shared/sprite_part_command.h"

/* S_80082E60: global state struct; field at offset 0xA (u8) selects which
 * of two callback functions is invoked. This is the same struct as
 * src/w_80040BB4.c's S_80082E60, which currently names this byte pad_A
 * (unused there) -- it should be renamed field_A and reconciled. */

/* Dispatches eligible entries to the selected callback with a shared value and successive words preceding the array. */
void upload_eligible_entries_by_mode(SpritePartCommand *entries, SpriteBundle **bundle_slot)
{
    SpritePartCommand *entry = entries;
    SpriteBundle **value_ptr = bundle_slot;
    s32 *value_cursor = (s32 *)entries;

    do {
        if (!(entry->flags & 0x60)) {
            value_cursor--;
            if (runtime_dispatch_state.mode == 1) {
                pack_texture_into_vram_narrow(entry, *value_ptr, *value_cursor);
            } else {
                pack_texture_into_vram_wide(entry, *value_ptr, *value_cursor);
            }
        }
    } while (!((entry++)->flags & 0x80));
}
