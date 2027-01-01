#include "engine/graphics/run_image_load_commands.h"

#include "common.h"
#include "engine/graphics.h"
#include "engine/resource.h"
#include "engine/texture/sprite_part_list.h"

/* The data of a command stands at a byte offset from the start of the command list: packed bytes, picture words, colours
 * or relocation records. */
static inline void *image_command_data(CdImageStreamCommand *commands, u32 offset) {
    return (u8 *)commands + offset;
}

/* Runs a list of image commands: unpacks or copies data, uploads pictures and palettes and relocates addresses. */
void run_image_load_commands(CdImageStreamCommand *commands, u32 *scratch) {
    CdImageStreamCommand *entry = commands;
    u16 next_offset;
    s32 color_index, index_flags_or_relocations, item_count;
    CdImageRelocation *reloc;
    s32 clut_id, palette_count;
    s32 case_or_flags;
    u16 *color;
    u16 *palettes; /* the colours of a palette command */
    s32 src_offset;
    s32 skip_flags;
    CdImageStreamCommand *command;

    for (;;) {
        case_or_flags = entry->header.type - 1;
        command = entry;
        switch (case_or_flags) {
        default:
            return;
        case IMAGE_PACKED - 1:
            decompress_lz(image_command_data(commands, command->header.source), scratch);
            LoadImage(&entry->args.area, scratch);
            DrawSync(GPU_SYNC_WAIT);
            break;
        case IMAGE_PICTURE - 1:
            LoadImage(&entry->args.area, image_command_data(commands, command->header.source));
            DrawSync(GPU_SYNC_WAIT);
            break;
        case IMAGE_PALETTES - 1:
            clut_id = entry->args.upload.clut_id;
            palette_count = entry->args.upload.palette_count;
            src_offset = command->header.source;
            skip_flags = (s16)entry->args.upload.flags;
            palettes = image_command_data(commands, src_offset);
            goto call_tile;
        case IMAGE_PALETTES_NOT_KEPT - 1:
            case_or_flags = entry->args.upload.flags;
            clut_id = entry->args.upload.clut_id;
            palette_count = entry->args.upload.palette_count;
            src_offset = command->header.source;
            case_or_flags |= PALETTES_NOT_KEPT;
            palettes = image_command_data(commands, src_offset);
            goto sign_flags;
        case IMAGE_PALETTES_BLEND_ALL - 1:
            palettes = image_command_data(commands, command->header.source);
            item_count = entry->args.upload.palette_count << PALETTE_BLOCK_SHIFT;
            color = palettes;
            color++;
            for (index_flags_or_relocations = 1; index_flags_or_relocations < item_count;
                 index_flags_or_relocations++) {
                *color |= PALETTE_STP_BIT;
                color++;
            }
            case_or_flags = entry->args.upload.flags;
            clut_id = entry->args.upload.clut_id;
            palette_count = entry->args.upload.palette_count;
            /* BUG: 4 is no flag; the other routine sets PALETTES_NOT_KEPT here, so this one remembers the palettes
             * unless the command's own flags say not to. */
            case_or_flags |= 4;
            goto sign_flags;
        case IMAGE_PALETTES_BLEND - 1:
            palettes = image_command_data(commands, command->header.source);
            color = palettes;
            item_count = entry->args.upload.palette_count;
            for (index_flags_or_relocations = 0; index_flags_or_relocations < item_count;
                 index_flags_or_relocations++) {
                color++;
                for (color_index = 1; color_index < PALETTE_COLORS; color_index++) {
                    *color |= PALETTE_STP_BIT;
                    color++;
                }
            }
            case_or_flags = entry->args.upload.flags;
            clut_id = entry->args.upload.clut_id;
            palette_count = entry->args.upload.palette_count;
            case_or_flags |= PALETTES_NOT_KEPT;
sign_flags:
            index_flags_or_relocations = case_or_flags << 16;
            index_flags_or_relocations >>= 16;
            skip_flags = index_flags_or_relocations;
call_tile:
            upload_vram_row_and_cache(palettes, clut_id, palette_count, skip_flags);
            DrawSync(GPU_SYNC_WAIT);
            break;
        case IMAGE_UNPACK - 1:
            src_offset = command->header.source;
            decompress_lz(image_command_data(commands, src_offset),
                          image_load_data_base + command->args.base_relative_copy.offset);
            break;
        case IMAGE_COPY - 1:
            memcpy(image_load_data_base,
                   image_command_data(commands, command->header.source),
                   command->args.base_relative_copy.size + command->args.base_relative_copy.offset);
            break;
        case IMAGE_RELOCATE - 1:
            /* BUG: the pointer is not advanced, so the first entry is relocated once per count and the others never. */
            reloc = image_command_data(commands, command->header.source);
            for (index_flags_or_relocations = entry->args.relocation_count; index_flags_or_relocations > 0;
                 index_flags_or_relocations--) {
                reloc->data.address = image_command_data(commands, reloc->data.offset);
            }
        }
        next_offset = entry->header.next;
        entry = (CdImageStreamCommand *)((u8 *)entry + next_offset);
        if (next_offset == IMAGE_COMMAND_END) {
            image_load_data_base = NULL;
            return;
        }
    }
}
