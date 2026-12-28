#include "slus/owned_80047468.h"
#include "shared/runtime_dispatch.h"
#include "common.h"
#include "engine/graphics.h"
#include "shared/sprite_part_command.h"

/* Packs a part list into video memory, narrow in the town and wide elsewhere, skipping callback and other-page parts;
 * data offsets stand before the list, backwards. */
void pack_sprite_textures_for_scene(SpritePartCommand *entries, SpriteBundle **bundle_slot)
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
