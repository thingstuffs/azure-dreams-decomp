#include "engine/graphics/image_commands.h"
#include "engine/cd_commands.h"
#include "common.h"

#include "engine/graphics.h"
#include "sdk/libc.h"
#include "sdk/libgpu.h"
#include "slus.h"
#include "engine/graphics/image_scratch.h"

/* With execute 0, queues the CD read of an image command stream and clears *load_done until it is in; else runs the
 * loaded commands. */
void run_cd_image_commands(CdReadCommand *read, u8 *load_done, s32 execute)
{
    CdImageStreamCommand *cmd;
    u8 *base;
    u32 *buffer;
    CdImageRelocation *reloc;
    u16 *color;
    CdImageStreamCommand *command;
    s32 index_or_flags;
    s32 color_idx;

    s32 count_or_flags;
    u8 *src_addr;
    s32 clut_id;
    s32 palette_count;
    u32 *buffer_base;
    void *palettes;
    u32 offset_or_base;

    if (execute == 0) {
        Control_CD(CdlReadN, read, 0);
        *load_done = 0;
        Control_CD(CD_QUEUE_CALLBACK, set_byte_one, load_done);
        return;
    }

    base = (u8 *)(read->sectors_and_destination & CD_READ_ADDRESS_MASK);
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
            count_or_flags = cmd->args.upload.flags;
            clut_id = cmd->args.upload.clut_id;
            palette_count = cmd->args.upload.palette_count;
            count_or_flags |= PALETTES_NOT_KEPT;
            offset_or_base = command->header.source;
            src_addr = base + offset_or_base;
            goto convert_flags;

        case IMAGE_PALETTES_BLEND_ALL:
            palettes = base + command->header.source;
            src_addr = palettes;
            count_or_flags = cmd->args.upload.palette_count << 4;
            color = palettes;
            color++;
            for (index_or_flags = 1; index_or_flags < count_or_flags; index_or_flags++) {
                *color++ |= 0x8000;
            }
            goto masked_tile;

        case IMAGE_PALETTES_BLEND:
            palettes = base + command->header.source;
            src_addr = palettes;
            count_or_flags = cmd->args.upload.palette_count;
            color = palettes;
            for (index_or_flags = 0; index_or_flags < count_or_flags; index_or_flags++) {
                color++;
                for (color_idx = 1; color_idx < 16; color_idx++, color++) {
                    *color |= 0x8000;
                }
            }

    masked_tile:
            count_or_flags = cmd->args.upload.flags;
            clut_id = cmd->args.upload.clut_id;
            palette_count = cmd->args.upload.palette_count;
            count_or_flags |= PALETTES_NOT_KEPT;
    convert_flags:
            index_or_flags = count_or_flags << 16;

            upload_vram_row_and_cache(src_addr, clut_id, palette_count, index_or_flags >> 16);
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
            index_or_flags = cmd->args.upload.clut_id;
            reloc = (CdImageRelocation *)(base + command->header.source);
            if (index_or_flags > 0) {
                offset_or_base = (u32)base | 0x80000000;
                do {
                    reloc->data.offset += offset_or_base;
                    index_or_flags--;
                    reloc++;
                } while (index_or_flags > 0);
            }
        }
        if (cmd->header.next == 0) {
            return;
        }
        cmd = (CdImageStreamCommand *)((u8 *)cmd + cmd->header.next);
    }
}
