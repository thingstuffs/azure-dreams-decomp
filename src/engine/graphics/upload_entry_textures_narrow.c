#include "engine/graphics/pack_texture_into_vram_narrow.h"
#include "common.h"
#include "engine/graphics.h"
#include "shared/sprite_part_command.h"

/* Packs into video memory, in the narrow layout, the textures of the parts that are neither callback nor other-page
 * parts; their data offsets stand before the list, backwards. */
void upload_entry_textures_narrow(SpritePartCommand *entries, SpriteBundle **bundle_slot) {
    SpritePartCommand *entry = entries;
    SpriteBundle **bundle_alias = bundle_slot;
    u16 *data_offsets = (u16 *)entries;

    do {
        if (!(entry->flags & (SPRITE_PART_CALLBACK | SPRITE_PART_OTHER_PAGE))) {
            data_offsets--;
            pack_texture_into_vram_narrow(entry, *bundle_alias, *data_offsets);
        }
    } while (!((entry++)->flags & SPRITE_PART_LAST));
}
