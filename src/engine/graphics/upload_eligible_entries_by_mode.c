#include "slus/owned_80047468.h"
#include "shared/runtime_dispatch.h"
#include "common.h"
#include "engine/graphics.h"
#include "shared/sprite_part_command.h"

/* Packs the parts of a list whose flags hold neither 0x20 nor 0x40 into video memory, narrow in mode 1 and wide in
 * the others. The data offset of the first of them stands directly before the list, the next one before that, and so
 * on; the part with flag 0x80 ends the list. */
void upload_eligible_entries_by_mode(SpritePartCommand *entries, SpriteBundle **bundle_slot)
{
    SpritePartCommand *entry = entries;
    SpriteBundle **value_ptr = bundle_slot;
    s32 *value_cursor = (s32 *)entries;

    do {
        if (!(entry->flags & (SPRITE_PART_CALLBACK | SPRITE_PART_OTHER_PAGE))) {
            value_cursor--;
            if (runtime_dispatch_state.mode == SCENE_CATEGORY_TOWN) {
                pack_texture_into_vram_narrow(entry, *value_ptr, *value_cursor);
            } else {
                pack_texture_into_vram_wide(entry, *value_ptr, *value_cursor);
            }
        }
    } while (!((entry++)->flags & SPRITE_PART_LAST));
}
