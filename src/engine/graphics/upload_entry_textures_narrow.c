#include "slus/owned_80047468.h"
#include "common.h"
#include "engine/graphics.h"
#include "shared/sprite_part_command.h"

/* Packs and uploads entries with flags 0x60 clear using data offsets stored before the array. */
void upload_entry_textures_narrow(SpritePartCommand *entries, SpriteBundle **bundle_slot)
{
    SpritePartCommand *entry = entries;
    SpriteBundle **source_record = bundle_slot;
    u16 *data_offsets = (u16 *)entries;

    do {
        if (!(entry->flags & 0x60)) {
            data_offsets--;
            pack_texture_into_vram_narrow(entry, *source_record, *data_offsets);
        }
    } while (!((entry++)->flags & 0x80));
}
