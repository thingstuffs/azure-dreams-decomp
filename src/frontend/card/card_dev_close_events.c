#include "common.h"
#include "frontend/card.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"


/* Closes the eight software and hardware card events and asserts on any failed close. */
void card_dev_close_events(void) {
    card_server_EnterCriticalSection();
    if (card_server_CloseEvent(dev_card_sw_done_event) == 0) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0xFD);
        card_server_exit(1);
    }
    if (card_server_CloseEvent(dev_card_sw_error_event) == 0) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0xFF);
        card_server_exit(1);
    }
    if (card_server_CloseEvent(dev_card_sw_timeout_event) == 0) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0x101);
        card_server_exit(1);
    }
    if (card_server_CloseEvent(dev_card_sw_new_event) == 0) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0x103);
        card_server_exit(1);
    }
    if (card_server_CloseEvent(dev_card_hw_done_event) == 0) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0x105);
        card_server_exit(1);
    }
    if (card_server_CloseEvent(dev_card_hw_error_event) == 0) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0x107);
        card_server_exit(1);
    }
    if (card_server_CloseEvent(dev_card_hw_timeout_event) == 0) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0x109);
        card_server_exit(1);
    }
    if (card_server_CloseEvent(dev_card_hw_new_event) == 0) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0x10B);
        card_server_exit(1);
    }
    card_server_ExitCriticalSection();
}
