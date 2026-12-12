#include "engine/graphics/image_commands.h"
#include "common.h"

/* Rodata owner: the row's switch emits its jump table into this object's .rodata,
 * placed at the retail address by config/slus_modules.json (assets/800.bin carve). */

#include "engine/graphics.h"
#include "sdk/libc.h"
#include "sdk/libgpu.h"
#include "slus.h"
#include "engine/graphics/image_scratch.h"

/* Processes a command stream for VRAM uploads, tile caching, memory copies, and pointer relocation. */
void run_cd_image_commands(u32 *stream_ref, u8 *state, s32 execute)
{
    CdImageUploadCommand *cmd;
    u8 *base;
    u8 *buffer;
    CdImageRelocation *reloc;
    u16 *color;
    CdImageCommand *header;
    s32 item_idx;
    s32 color_idx;
    s32 flags;
    
    s32 item_count;
    s32 command_idx;
    s32 src_addr;
    s32 vram_offset;
    s32 tile_count;
    u8 *buffer_base;
    void *tile_src;
    u32 *input;

    input = stream_ref;
    if (execute == 0) {
        Control_CD(6, input, 0);
        *state = 0;
        Control_CD(0xFF, set_byte_one, state);
        return;
    }

    base = (u8 *)(*input & 0x7FFFFF);
    cmd = (CdImageUploadCommand *)((u32)base | 0x80000000);
    base = (u8 *)cmd;
    DrawSync(0);
    buffer_base = gpu_scratch_buffer_base;
    gpu_scratch_write_pointer = buffer_base;
    buffer = buffer_base;

    while (1) {
        command_idx = cmd->header.type - 1;
        header = &cmd->header;
        switch (command_idx) {
        default:
            return;

        case 0:
        decompress_lz(base + header->source, buffer);
        LoadImage(&cmd->x, buffer);
        DrawSync(0);
        if (cmd->header.next == 0) {
            return;
        }
        cmd = (CdImageUploadCommand *)((u8 *)cmd + cmd->header.next);
        continue;

        case 4:
        LoadImage(&cmd->x, base + header->source);
        DrawSync(0);
        if (cmd->header.next == 0) {
            return;
        }
        cmd = (CdImageUploadCommand *)((u8 *)cmd + cmd->header.next);
        continue;

        case 1:
        {
            s32 source_offset;

            vram_offset = cmd->x;
            tile_count = cmd->y;
            source_offset = header->source;
            flags = cmd->flags;
            src_addr = (s32)(base + source_offset);
            upload_vram_row_and_cache(src_addr, vram_offset, tile_count, flags);
            DrawSync(0);
            break;
        }
        case 5:
        item_count = (u16)cmd->flags;
        vram_offset = cmd->x;
        tile_count = cmd->y;
        src_addr = header->source;
        item_count |= 2;
        tile_src = base + src_addr;
        src_addr = (s32)tile_src;
        goto convert_flags;

        case 6:
        tile_src = base + header->source;
        src_addr = (s32)tile_src;
        item_count = (s32)cmd->y << 4;
        color = (u16 *)tile_src + 1;
        item_idx = 1;
        while (item_idx < item_count) {
            *color |= 0x8000;
            item_idx++;
            color++;
        }
        goto masked_tile;

        case 7:
        tile_src = base + header->source;
        src_addr = (s32)tile_src;
        item_count = cmd->y;
        color = tile_src;
        item_idx = 0;
        if (item_count != 0) {
            do {
                color++;
                color_idx = 1;
                do {
                    *color |= 0x8000;
                    color_idx++;
                    color++;
                } while (color_idx < 16);
                item_idx++;
            } while (item_idx < item_count);
        }

    masked_tile:
        item_count = (u16)cmd->flags;
        vram_offset = cmd->x;
        tile_count = cmd->y;
        item_count |= 2;
    convert_flags:
        item_idx = (u32)item_count << 16;
        flags = item_idx >> 16;

        upload_vram_row_and_cache(src_addr, vram_offset, tile_count, flags);
        DrawSync(0);
        break;

        case 2:
        decompress_lz(base + header->source, ((CdImageCopyCommand *)header)->destination);
        if (cmd->header.next == 0) {
            return;
        }
        cmd = (CdImageUploadCommand *)((u8 *)cmd + cmd->header.next);
        continue;

        case 3:
        {
            CdImageCopyCommand *copy = (CdImageCopyCommand *)header;
            memcpy(copy->destination, base + header->source, copy->size);
        }
        if (cmd->header.next == 0) {
            return;
        }
        cmd = (CdImageUploadCommand *)((u8 *)cmd + cmd->header.next);
        continue;

        case 8:
        item_idx = cmd->x;
        reloc = (CdImageRelocation *)(base + header->source);
        if (item_idx > 0) {
            u32 reloc_base = (u32)base | 0x80000000;
            do {
                reloc->address += reloc_base;
                item_idx--;
                reloc++;
            } while (item_idx > 0);
        }
        }
        if (cmd->header.next == 0) {
            return;
        }
        cmd = (CdImageUploadCommand *)((u8 *)cmd + cmd->header.next);
    }
}
