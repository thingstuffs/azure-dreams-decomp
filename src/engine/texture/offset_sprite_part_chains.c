#include "common.h"

#include "engine/texture.h"
#include "engine/texture/sprite_part_list.h"
#include "shared/sprite_part_command.h"

typedef struct S_80047054_0 {
    s32 unk_00;
    s32 unk_04;
    u32 unk_08;
} S_80047054_0;   /* header in offset_sprite_part_chains */

/* Offsets the texture page and palette words of unprocessed kind-2 part chains and marks them processed. */
void offset_sprite_part_chains(void *data, s32 flagged_x_offset, s32 y_offset, s32 x_offset)
{
    S_80047054_0 *header = data;
    s32 skip_bytes;
    u32 entry_addr;
    u8 *entry;
    SpritePartListEntry *item;
    SpritePartCommand *part;
    s32 part_entry_type;
    u32 entries_end;
    u16 x_or_end_flag;
    u8 flags;

    skip_bytes = header->unk_04 << 2;
    entry_addr = header->unk_00 + skip_bytes;
    skip_bytes = header->unk_08;
    if (entry_addr < skip_bytes) {
        part_entry_type = 2;
        entry = (u8 *)entry_addr;
        item = (SpritePartListEntry *)entry;
        do {
            if (item->kind == part_entry_type) {
                part = item->parts;
                flags = part->flags;
                if (!(flags & 8)) {
                    part->flags = flags | 8;
                    do {
                        if (part->flags & 0x40) {
                            x_or_end_flag = part->tpage + flagged_x_offset;
                        } else {
                            x_or_end_flag = part->tpage + x_offset;
                        }
                        part->tpage = x_or_end_flag;
                        if (!(part->flags & 0x20)) {
                            part->clut = part->clut + y_offset;
                        }
                        x_or_end_flag = part->flags & 0x80;
                        part++;
                    } while (!x_or_end_flag);
                }
                entries_end = header->unk_08;
            } else {
                entries_end = header->unk_08;
            }
            entry_addr += sizeof(SpritePartListEntry);
            item++;
        } while (entry_addr < entries_end);
    }
}
