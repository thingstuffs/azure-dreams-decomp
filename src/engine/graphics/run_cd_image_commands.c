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
    u32 *buffer;
    CdImageRelocation *reloc;
    u16 *color;
    CdImageStreamCommand *command;
    s32 item_idx;
    s32 color_idx;

    s32 item_count;
    u8 *src_addr;
    s32 vram_offset;
    s32 tile_count;
    u32 *buffer_base;
    void *tile_src;
    u32 address;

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

        case IMAGE_PACKED:
            decompress_lz(base + command->header.source, buffer);
            LoadImage(&cmd->args.area, buffer);
            DrawSync(0);
            break;

        case IMAGE_PICTURE:
            LoadImage(&cmd->args.area, (u32 *)(base + command->header.source));
            DrawSync(0);
            break;

        case IMAGE_PALETTES:
            upload_vram_row_and_cache(base + command->header.source, cmd->args.upload.clut_id, cmd->args.upload.palette_count, (s16)cmd->args.upload.flags);
            DrawSync(0);
            break;

        case IMAGE_PALETTES_NOT_KEPT:
            item_count = cmd->args.upload.flags;
            vram_offset = cmd->args.upload.clut_id;
            tile_count = cmd->args.upload.palette_count;
            item_count |= PALETTES_NOT_KEPT;
            address = command->header.source;
            src_addr = base + address;
            goto convert_flags;

        case IMAGE_PALETTES_BLEND_ALL:
            tile_src = base + command->header.source;
            src_addr = tile_src;
            item_count = cmd->args.upload.palette_count << 4;
            color = tile_src;
            color++;
            for (item_idx = 1; item_idx < item_count; item_idx++) {
                *color++ |= 0x8000;
            }
            goto masked_tile;

        case IMAGE_PALETTES_BLEND:
            tile_src = base + command->header.source;
            src_addr = tile_src;
            item_count = cmd->args.upload.palette_count;
            color = tile_src;
            for (item_idx = 0; item_idx < item_count; item_idx++) {
                color++;
                for (color_idx = 1; color_idx < 16; color_idx++, color++) {
                    *color |= 0x8000;
                }
            }

    masked_tile:
            item_count = cmd->args.upload.flags;
            vram_offset = cmd->args.upload.clut_id;
            tile_count = cmd->args.upload.palette_count;
            item_count |= PALETTES_NOT_KEPT;
    convert_flags:
            item_idx = item_count << 16;

            upload_vram_row_and_cache(src_addr, vram_offset, tile_count, item_idx >> 16);
            DrawSync(0);
            break;

        case IMAGE_UNPACK:
            decompress_lz(base + command->header.source, command->args.copy.destination);
            break;

        case IMAGE_COPY:
            memcpy(command->args.copy.destination, base + command->header.source,
                command->args.copy.size);
            break;

        case IMAGE_RELOCATE:
            item_idx = cmd->args.upload.clut_id;
            reloc = (CdImageRelocation *)(base + command->header.source);
            if (item_idx > 0) {
                address = (u32)base | 0x80000000;
                do {
                    reloc->address += address;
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
