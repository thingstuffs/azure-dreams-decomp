#include "engine/graphics/image_commands.h"
#include "engine/cd_commands.h"
#include "common.h"

#include "engine/graphics.h"
#include "sdk/libc.h"
#include "sdk/libgpu.h"
#include "slus.h"
#include "engine/graphics/image_scratch.h"

/* Processes a command stream for VRAM uploads, tile caching, memory copies, and pointer relocation. */
void run_cd_image_commands(u32 *stream_ref, u8 *state, s32 execute)
{
    CdImageStreamCommand *cmd;
    u8 *base;
    u8 *buffer;
    CdImageRelocation *reloc;
    u16 *color;
    CdImageStreamCommand *command;
    s32 item_idx;
    s32 color_idx;

    s32 item_count;
    u8 *src_addr;
    s32 vram_offset;
    s32 tile_count;
    u8 *buffer_base;
    void *tile_src;

    if (execute == 0) {
        Control_CD(CdlReadN, stream_ref, 0);
        *state = 0;
        Control_CD(CD_QUEUE_CALLBACK, set_byte_one, state);
        return;
    }

    base = (u8 *)(*stream_ref & 0x7FFFFF);
    cmd = (CdImageStreamCommand *)((u32)base | 0x80000000);
    base = (u8 *)cmd;
    DrawSync(0);
    buffer_base = gpu_scratch_buffer_base;
    gpu_scratch_write_pointer = buffer_base;
    buffer = buffer_base;

    while (1) {
        command = cmd;
        switch (cmd->header.type) {
        default:
            return;

        case 1:
            decompress_lz(base + command->header.source, buffer);
            LoadImage(&cmd->args.upload.x, buffer);
            DrawSync(0);
            break;

        case 5:
            LoadImage(&cmd->args.upload.x, base + command->header.source);
            DrawSync(0);
            break;

        case 2:
            upload_vram_row_and_cache(base + command->header.source, cmd->args.upload.x, cmd->args.upload.y, cmd->args.upload.flags);
            DrawSync(0);
            break;

        case 6:
            item_count = (u16)cmd->args.upload.flags;
            vram_offset = cmd->args.upload.x;
            tile_count = cmd->args.upload.y;
            item_count |= 2;
            src_addr = (u8 *)command->header.source;
            tile_src = base + (s32)src_addr;
            src_addr = tile_src;
            goto convert_flags;

        case 7:
            tile_src = base + command->header.source;
            src_addr = tile_src;
            item_count = cmd->args.upload.y << 4;
            color = tile_src;
            color++;
            for (item_idx = 1; item_idx < item_count; item_idx++) {
                *color++ |= 0x8000;
            }
            goto masked_tile;

        case 8:
            tile_src = base + command->header.source;
            src_addr = tile_src;
            item_count = cmd->args.upload.y;
            color = tile_src;
            for (item_idx = 0; item_idx < item_count; item_idx++) {
                color++;
                for (color_idx = 1; color_idx < 16; color_idx++, color++) {
                    *color |= 0x8000;
                }
            }

    masked_tile:
            item_count = (u16)cmd->args.upload.flags;
            vram_offset = cmd->args.upload.x;
            tile_count = cmd->args.upload.y;
            item_count |= 2;
    convert_flags:
            item_idx = item_count << 16;

            upload_vram_row_and_cache(src_addr, vram_offset, tile_count, item_idx >> 16);
            DrawSync(0);
            break;

        case 3:
            decompress_lz(base + command->header.source, command->args.copy.destination);
            break;

        case 4:
            memcpy(command->args.copy.destination, base + command->header.source,
                command->args.copy.size);
            break;

        case 9:
            item_idx = cmd->args.upload.x;
            reloc = (CdImageRelocation *)(base + command->header.source);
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
        cmd = (CdImageStreamCommand *)((u8 *)cmd + cmd->header.next);
    }
}
