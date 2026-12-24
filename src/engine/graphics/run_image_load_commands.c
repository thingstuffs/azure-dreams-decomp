#include "slus/jtbl_80041344.h"

#include "common.h"
#include "engine/graphics.h"
#include "engine/resource.h"


/* Runs image commands to decompress, upload or copy data, adjust palettes and relocate pointers. */
void run_image_load_commands(s32 data_base, void *scratch)
{
    S_80041344 *entry = (S_80041344 *)data_base;
    u16 entry_size;
    s32 color_index, item_index, item_count;
    s32 reloc_addr;
    s32 vram_offset, palette_count;
    s32 cmd_index;
    u16 *color;
    u16 *src;
    s32 src_offset;
    s32 flags;
    S_80041344 *command;

    for (;;) {
        cmd_index = entry->cmd - 1;
        command = entry;
        switch (cmd_index) {
        default:
            return;
        case 0:
            decompress_lz((void *)(data_base + command->offset), scratch);
            LoadImage(&entry->u, scratch);
            DrawSync(0);
            break;
        case 4:
            LoadImage(&entry->u, (void *)(data_base + command->offset));
            DrawSync(0);
            break;
        case 1:
            vram_offset = entry->u.t.x;
            palette_count = entry->u.t.y;
            src_offset = command->offset;
            flags = (s16)entry->u.t.w;
            src = (u16 *)(data_base + src_offset);
            goto call_tile;
        case 5:
            cmd_index = entry->u.t.w;
            vram_offset = entry->u.t.x;
            palette_count = entry->u.t.y;
            src_offset = command->offset;
            cmd_index |= 2;
            src = (u16 *)(data_base + src_offset);
            goto sign_flags;
        case 6:
            src = (u16 *)(data_base + command->offset);
            item_count = entry->u.t.y << 4;
            color = src;
            color++;
            for (item_index = 1; item_index < item_count; item_index++) {
                *color |= 0x8000;
                color++;
            }
            cmd_index = entry->u.t.w;
            vram_offset = entry->u.t.x;
            palette_count = entry->u.t.y;
            cmd_index |= 4;
            goto sign_flags;
        case 7:
            src = (u16 *)(data_base + command->offset);
            color = src;
            item_count = entry->u.t.y;
            for (item_index = 0; item_index < item_count; item_index++) {
                color++;
                for (color_index = 1; color_index < 16; color_index++) {
                    *color |= 0x8000;
                    color++;
                }
            }
            cmd_index = entry->u.t.w;
            vram_offset = entry->u.t.x;
            palette_count = entry->u.t.y;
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
            src_offset = command->offset;
            decompress_lz((void *)(data_base + src_offset),
                          image_load_data_base + command->u.m.a);
            break;
        case 3:
            memcpy(image_load_data_base,
                   (void *)(data_base + command->offset),
                   command->u.m.b + command->u.m.a);
            break;
        case 8:
            reloc_addr = data_base + command->offset;
            for (item_index = entry->u.t.x; item_index > 0; item_index--) {
                s32 *target = (s32 *)(reloc_addr + 4);
                *target = data_base + *target;
            }
        }
        entry_size = entry->size;
        entry = (S_80041344 *)((u8 *)entry + entry_size);
        if (entry_size == 0) {
            image_load_data_base = 0;
            return;
        }
    }
}
