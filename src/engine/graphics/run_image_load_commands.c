#include "slus/jtbl_80041344.h"

#include "common.h"
#include "engine/graphics.h"
#include "engine/resource.h"


/* Runs image commands to decompress, upload or copy data, adjust palettes and relocate pointers. */
void run_image_load_commands(u8 *data_base, void *scratch)
{
    CdImageStreamCommand *entry = (CdImageStreamCommand *)data_base;
    u16 entry_size;
    s32 color_index, item_index, item_count;
    CdImageRelocation *reloc;
    s32 vram_offset, palette_count;
    s32 cmd_index;
    u16 *color;
    u8 *src;
    s32 src_offset;
    s32 flags;
    CdImageStreamCommand *command;

    for (;;) {
        cmd_index = entry->header.type - 1;
        command = entry;
        switch (cmd_index) {
        default:
            return;
        case 0:
            decompress_lz(data_base + command->header.source, scratch);
            LoadImage(&entry->args.upload.x, scratch);
            DrawSync(0);
            break;
        case 4:
            LoadImage(&entry->args.upload.x, (u32 *)(data_base + command->header.source));
            DrawSync(0);
            break;
        case 1:
            vram_offset = entry->args.upload.x;
            palette_count = entry->args.upload.y;
            src_offset = command->header.source;
            flags = (s16)entry->args.upload.flags;
            src = data_base + src_offset;
            goto call_tile;
        case 5:
            cmd_index = entry->args.upload.flags;
            vram_offset = entry->args.upload.x;
            palette_count = entry->args.upload.y;
            src_offset = command->header.source;
            cmd_index |= 2;
            src = data_base + src_offset;
            goto sign_flags;
        case 6:
            src = data_base + command->header.source;
            item_count = entry->args.upload.y << 4;
            color = (u16 *)src;
            color++;
            for (item_index = 1; item_index < item_count; item_index++) {
                *color |= 0x8000;
                color++;
            }
            cmd_index = entry->args.upload.flags;
            vram_offset = entry->args.upload.x;
            palette_count = entry->args.upload.y;
            cmd_index |= 4;
            goto sign_flags;
        case 7:
            src = data_base + command->header.source;
            color = (u16 *)src;
            item_count = entry->args.upload.y;
            for (item_index = 0; item_index < item_count; item_index++) {
                color++;
                for (color_index = 1; color_index < 16; color_index++) {
                    *color |= 0x8000;
                    color++;
                }
            }
            cmd_index = entry->args.upload.flags;
            vram_offset = entry->args.upload.x;
            palette_count = entry->args.upload.y;
            cmd_index |= 2;
sign_flags:
            item_index = cmd_index << 16;
            item_index >>= 16;
            flags = item_index;
call_tile:
            upload_vram_row_and_cache(src, vram_offset, palette_count, flags);
            DrawSync(0);
            break;
        case 2:
            src_offset = command->header.source;
            decompress_lz(data_base + src_offset,
                          image_load_data_base + command->args.copy_at_offset.offset);
            break;
        case 3:
            memcpy(image_load_data_base,
                   data_base + command->header.source,
                   command->args.copy_at_offset.size + command->args.copy_at_offset.offset);
            break;
        case 8:
            /* BUG: the pointer is not advanced, so the first entry is relocated once per count and the others never. */
            reloc = (CdImageRelocation *)(data_base + command->header.source);
            for (item_index = entry->args.upload.x; item_index > 0; item_index--) {
                reloc->address = (u32)data_base + reloc->address;
            }
        }
        entry_size = entry->header.next;
        entry = (CdImageStreamCommand *)((u8 *)entry + entry_size);
        if (entry_size == 0) {
            image_load_data_base = 0;
            return;
        }
    }
}
