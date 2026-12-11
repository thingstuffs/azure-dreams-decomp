#include "common.h"
#include "engine/graphics.h"
#include "shared/sprite_part_command.h"

extern void pack_texture_into_vram_narrow(SpritePartCommand *part, void *source, s32 data_offset);

/* Packs and uploads entries with flags 0x60 clear using data offsets stored before the array. */
void upload_entry_textures_narrow(SpritePartCommand *entries, void **source_record_ptr)
{
    SpritePartCommand *entry = entries;
    void **source_record = source_record_ptr;
    u16 *data_offsets = (u16 *)entries;

    do {
        if (!(entry->flags & 0x60)) {
            data_offsets--;
            pack_texture_into_vram_narrow(entry, *source_record, *data_offsets);
        }
    } while (!((entry++)->flags & 0x80));
}
