#include "common.h"
#include "frontend/libcard.h"
#include "frontend/libcard/message.h"
#include "slus/display_commands.h"
#include "main/data.h"
#include "sdk/libgpu.h"

/* Build four shaded quads of half the given width and height between draw mode commands; return the next command
 * slot. */
void *card_boot_build_shaded_panel_packets(CommandSlot *start, u32 width, u32 height) {
    u32 half_height;
    s32 packet_index;
    u8 *table_entry;
    CommandSlot *slot = start;
    s8 opcode;
    s32 main_color;
    s32 dark_color;
    s32 half_width;

    start->mode.opcode = DISPLAY_DRAW_MODE;
    start->mode.tpage = BLEND_ADD;
    start->mode.dither = GPU_DITHER_OFF;
    slot++;
    packet_index = 0;
    opcode = GPU_POLY_G4;
    main_color = CARD_PANEL_MAIN_RGB;
    dark_color = CARD_PANEL_DARK_RGB;
    half_width = (s32) ((width >> 0x1F) + width) >> 1;
    half_height = (s32) ((height >> 0x1F) + height) >> 1;
    do {
        table_entry = &card_shaded_panel_packet_tags[packet_index];
        packet_index += 1;
        slot->color.code = opcode;
        slot->color.color = main_color;
        slot[1].colors.vertex1_color = main_color;
        slot[1].colors.vertex2_color = main_color;
        slot[1].colors.vertex3_color = dark_color;
        slot->color.width = half_width;
        slot->color.height = half_height;
        slot->color.flags = *table_entry;
        slot += DISPLAY_SHADED_SLOTS;
    } while (packet_index < CARD_PANEL_QUADS);
    slot->mode.opcode = DISPLAY_DRAW_MODE;
    slot->mode.tpage = BLEND_ADD;
    slot->mode.dither = GPU_DITHER_ON;
    slot->mode.flags = DISPLAY_LAST;
    return slot + 1;
}
