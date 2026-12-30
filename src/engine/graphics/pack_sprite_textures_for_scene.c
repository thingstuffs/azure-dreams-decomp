#include "engine/graphics/pack_texture_into_vram_narrow.h"
#include "shared/runtime_dispatch.h"
#include "common.h"
#include "engine/graphics.h"
#include "shared/sprite_part_command.h"

/* Packs a part list into video memory, narrow in the town and wide elsewhere, skipping callback and other-page parts;
 * data offsets stand before the list, backwards. */
void pack_sprite_textures_for_scene(SpritePartCommand *entries, SpriteBundle **bundle_slot) {
    SpritePartCommand *entry = entries;
    SpriteBundle **bundle_alias = bundle_slot;
    s32 *data_offsets = (s32 *)entries;

    do {
        if (!(entry->flags & (SPRITE_PART_CALLBACK | SPRITE_PART_OTHER_PAGE))) {
            data_offsets--;
            if (runtime_dispatch_state.mode == SCENE_CATEGORY_TOWN) {
                pack_texture_into_vram_narrow(entry, *bundle_alias, *data_offsets);
            } else {
                pack_texture_into_vram_wide(entry, *bundle_alias, *data_offsets);
            }
        }
    } while (!((entry++)->flags & SPRITE_PART_LAST));
}
