#include "engine/graphics/image_commands.h"
#include "engine/cd_commands.h"
#include "common.h"

#include "engine/graphics.h"
#include "sdk/libc.h"
#include "sdk/libgpu.h"
#include "slus.h"
#include "engine/graphics/image_scratch.h"
#include "engine/texture/sprite_part_list.h"

/* With execute 0, queues the CD read of an image command stream and clears *load_done until it is in; else runs the
 * loaded commands. */
void run_cd_image_commands(CdReadCommand *read, u8 *load_done, s32 execute) {
    CdImageStreamCommand *cmd;
    u8 *base;
    u32 *scratch;
    CdImageRelocation *reloc;
    u16 *color;
    CdImageStreamCommand *command;
    s32 index_flags_or_relocations;
    s32 color_idx;

    s32 flags_or_color_count;
    u8 *palette_colors;
    s32 clut_id;
    s32 palette_count;
    u32 *buffer_base;
    void *palettes;
    u32 offset_or_base;

    if (execute == IMAGE_QUEUE_READ) {
        Control_CD(CdlReadN, read, NULL);
        *load_done = 0;
        Control_CD(CD_QUEUE_CALLBACK, set_byte_one, load_done);
        return;
    }

    base = (u8 *)(read->sectors_and_destination & CD_READ_ADDRESS_MASK);
    cmd = (CdImageStreamCommand *)((u32)base | PSX_KSEG0_BASE);
    base = (u8 *)cmd;
    DrawSync(GPU_SYNC_WAIT);
    buffer_base = gpu_scratch_buffer_base;
    gpu_scratch_write_pointer = buffer_base;
    scratch = buffer_base;

    while (1) {
        command = cmd;
        switch (cmd->header.type) {
        default:
            return;

        case IMAGE_PACKED:
            decompress_lz(base + command->header.source, scratch);
            LoadImage(&cmd->args.area, scratch);
            DrawSync(GPU_SYNC_WAIT);
            break;

        case IMAGE_PICTURE:
            LoadImage(&cmd->args.area, (u32 *)(base + command->header.source));
            DrawSync(GPU_SYNC_WAIT);
            break;

        case IMAGE_PALETTES:
            upload_vram_row_and_cache(base + command->header.source, cmd->args.upload.clut_id,
                                      cmd->args.upload.palette_count, (s16)cmd->args.upload.flags);
            DrawSync(GPU_SYNC_WAIT);
            break;

        case IMAGE_PALETTES_NOT_KEPT:
            flags_or_color_count = cmd->args.upload.flags;
            clut_id = cmd->args.upload.clut_id;
            palette_count = cmd->args.upload.palette_count;
            flags_or_color_count |= PALETTES_NOT_KEPT;
            offset_or_base = command->header.source;
            palette_colors = base + offset_or_base;
            goto convert_flags;

        case IMAGE_PALETTES_BLEND_ALL:
            palettes = base + command->header.source;
            palette_colors = palettes;
            flags_or_color_count = cmd->args.upload.palette_count << PALETTE_BLOCK_SHIFT;
            color = palettes;
            color++;
            for (index_flags_or_relocations = 1; index_flags_or_relocations < flags_or_color_count;
                 index_flags_or_relocations++) {
                *color++ |= PALETTE_STP_BIT;
            }
            goto masked_tile;

        case IMAGE_PALETTES_BLEND:
            palettes = base + command->header.source;
            palette_colors = palettes;
            flags_or_color_count = cmd->args.upload.palette_count;
            color = palettes;
            for (index_flags_or_relocations = 0; index_flags_or_relocations < flags_or_color_count;
                 index_flags_or_relocations++) {
                color++;
                for (color_idx = 1; color_idx < PALETTE_COLORS; color_idx++, color++) {
                    *color |= PALETTE_STP_BIT;
                }
            }

masked_tile:
            flags_or_color_count = cmd->args.upload.flags;
            clut_id = cmd->args.upload.clut_id;
            palette_count = cmd->args.upload.palette_count;
            flags_or_color_count |= PALETTES_NOT_KEPT;
convert_flags:
            index_flags_or_relocations = flags_or_color_count << 16;
            flags_or_color_count = index_flags_or_relocations >> 16;
            upload_vram_row_and_cache(palette_colors, clut_id, palette_count, flags_or_color_count);
            DrawSync(GPU_SYNC_WAIT);
            break;

        case IMAGE_UNPACK:
            decompress_lz(base + command->header.source, command->args.copy.destination);
            break;

        case IMAGE_COPY:
            memcpy(command->args.copy.destination, base + command->header.source,
                   command->args.copy.size);
            break;

        case IMAGE_RELOCATE:
            index_flags_or_relocations = cmd->args.relocation_count;
            reloc = (CdImageRelocation *)(base + command->header.source);
            if (index_flags_or_relocations > 0) {
                offset_or_base = (u32)base | PSX_KSEG0_BASE;
                do {
                    reloc->target.offset += offset_or_base;
                    index_flags_or_relocations--;
                    reloc++;
                } while (index_flags_or_relocations > 0);
            }
        }
        if (cmd->header.next == IMAGE_COMMAND_END) {
            return;
        }
        cmd = (CdImageStreamCommand *)((u8 *)cmd + cmd->header.next);
    }
}
