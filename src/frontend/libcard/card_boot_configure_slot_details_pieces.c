#include "common.h"
#include "frontend/libcard.h"
#include "frontend/libcard/message.h"
#include "main/data.h"

/* Initialize window data and configure the four window objects. */
void card_boot_configure_slot_details_pieces(CardBootSlotDetails *window_state) {
    CardShadedPanelPackets *window_data;
    CardBootSlotDetailsEntry *window;

    window_data = &window_state->panel_packets;
    card_boot_build_shaded_panel_packets(window_data, 0xF8, 0x48);

    window = window_state->pointers[3];
    window->display.block->fields.x = 0xA0;
    window->display.block->fields.y = 0xB0;
    window->display.draw_commands = window_data;

    window = window_state->pointers[0];
    window->display.block->fields.x = 0x60;
    window->display.block->fields.y = 0x88;
    window->display.draw_commands = &card_boot_slot_details_piece_0_parts;

    window = window_state->pointers[1];
    window->display.block->fields.x = 0xD0;
    window->display.block->fields.y = 0x88;
    window->display.draw_commands = &card_boot_slot_details_piece_1_parts;

    window = window_state->pointers[2];
    window->display.block->fields.x = 0x20;
    window->display.block->fields.y = 0x88;
    window->display.draw_commands = &card_boot_slot_details_piece_2_parts;
}
