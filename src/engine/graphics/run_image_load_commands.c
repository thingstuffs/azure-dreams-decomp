#include "slus/jtbl_80041344.h"

#include "common.h"
#include "engine/graphics.h"
#include "engine/resource.h"


/* Runs a list of image commands: unpacks or copies data, uploads pictures and palettes and relocates addresses. */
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
        case IMAGE_PACKED - 1:
            decompress_lz(data_base + command->header.source, scratch);
            LoadImage(&entry->args.area, scratch);
            DrawSync(0);
            break;
        case IMAGE_PICTURE - 1:
            LoadImage(&entry->args.area, (u32 *)(data_base + command->header.source));
            DrawSync(0);
            break;
        case IMAGE_PALETTES - 1:
            vram_offset = entry->args.upload.clut_id;
            palette_count = entry->args.upload.palette_count;
            src_offset = command->header.source;
            flags = (s16)entry->args.upload.flags;
            src = data_base + src_offset;
            goto call_tile;
        case IMAGE_PALETTES_NOT_KEPT - 1:
            cmd_index = entry->args.upload.flags;
            vram_offset = entry->args.upload.clut_id;
            palette_count = entry->args.upload.palette_count;
            src_offset = command->header.source;
            cmd_index |= PALETTES_NOT_KEPT;
            src = data_base + src_offset;
            goto sign_flags;
        case IMAGE_PALETTES_BLEND_ALL - 1:
            src = data_base + command->header.source;
            item_count = entry->args.upload.palette_count << 4;
            color = (u16 *)src;
            color++;
            for (item_index = 1; item_index < item_count; item_index++) {
                *color |= 0x8000;
                color++;
            }
            cmd_index = entry->args.upload.flags;
            vram_offset = entry->args.upload.clut_id;
            palette_count = entry->args.upload.palette_count;
            /* BUG: 4 is no flag; the other routine sets PALETTES_NOT_KEPT here, so this one remembers the palettes. */
            cmd_index |= 4;
            goto sign_flags;
        case IMAGE_PALETTES_BLEND - 1:
            src = data_base + command->header.source;
            color = (u16 *)src;
            item_count = entry->args.upload.palette_count;
            for (item_index = 0; item_index < item_count; item_index++) {
                color++;
                for (color_index = 1; color_index < 16; color_index++) {
                    *color |= 0x8000;
                    color++;
                }
            }
            cmd_index = entry->args.upload.flags;
            vram_offset = entry->args.upload.clut_id;
            palette_count = entry->args.upload.palette_count;
            cmd_index |= PALETTES_NOT_KEPT;
sign_flags:
            item_index = cmd_index << 16;
            item_index >>= 16;
            flags = item_index;
call_tile:
            upload_vram_row_and_cache(src, vram_offset, palette_count, flags);
            DrawSync(0);
            break;
        case IMAGE_UNPACK - 1:
            src_offset = command->header.source;
            decompress_lz(data_base + src_offset,
                          image_load_data_base + command->args.base_relative_copy.offset);
            break;
        case IMAGE_COPY - 1:
            memcpy(image_load_data_base,
                   data_base + command->header.source,
                   command->args.base_relative_copy.size + command->args.base_relative_copy.offset);
            break;
        case IMAGE_RELOCATE - 1:
            /* BUG: the pointer is not advanced, so the first entry is relocated once per count and the others never. */
            reloc = (CdImageRelocation *)(data_base + command->header.source);
            for (item_index = entry->args.upload.clut_id; item_index > 0; item_index--) {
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
