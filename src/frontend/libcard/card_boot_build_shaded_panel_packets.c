#include "common.h"
#include "frontend/libcard.h"
#include "frontend/libcard/message.h"
#include "slus/display_commands.h"
#include "main/data.h"

/* Initialize four graphics packets with shared colors and halved coordinates. */
void *card_boot_build_shaded_panel_packets(CommandSlot *start, u32 x, u32 y) {
    s32 packet_index;
    u8 *table_entry;
    CommandSlot *slot = start;
    s8 opcode;
    s32 main_color;
    s32 dark_color;
    s32 half_x;

    start->mode.opcode = DISPLAY_DRAW_MODE;
    start->mode.tpage = 0x20;
    start->mode.dither = 0;
    slot++;
    packet_index = 0;
    opcode = GPU_POLY_G4;
    main_color = 0x9CBCBC;
    dark_color = 0x8C9C9C;
    half_x = (s32) ((x >> 0x1F) + x) >> 1;
    x = (s32) ((y >> 0x1F) + y) >> 1;
    do {
        table_entry = &card_shaded_panel_packet_tags[packet_index];
        packet_index += 1;
        slot->color.code = opcode;
        slot->color.color = main_color;
        slot[1].colors.vertex1_color = main_color;
        slot[1].colors.vertex2_color = main_color;
        slot[1].colors.vertex3_color = dark_color;
        slot->color.width = half_x;
        slot->color.height = x;
        slot->color.flags = *table_entry;
        slot += 2;
    } while (packet_index < 4);
    slot->mode.opcode = DISPLAY_DRAW_MODE;
    slot->mode.tpage = 0x20;
    slot->mode.dither = 1;
    slot->mode.flags = DISPLAY_LAST;
    return slot + 1;
}
