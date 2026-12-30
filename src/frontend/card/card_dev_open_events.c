#include "common.h"
#include "sdk/libapi.h"
#include "frontend/card.h"
#include "main/data.h"
#include "frontend/card/server_imports.h"

/* Opens and enables memory card events, asserting that each operation succeeds. */
void card_dev_open_events(void) {
    s32 event_handle;
    card_server_EnterCriticalSection();
    event_handle = card_server_OpenEvent(SwCARD, EvSpIOE, EvMdNOINTR, NULL);
    dev_card_sw_done_event = event_handle;
    if (event_handle == -1) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0xB4);
        card_server_exit(1);
    }
    event_handle = card_server_OpenEvent(SwCARD, EvSpERROR, EvMdNOINTR, NULL);
    dev_card_sw_error_event = event_handle;
    if (event_handle == -1) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0xB6);
        card_server_exit(1);
    }
    event_handle = card_server_OpenEvent(SwCARD, EvSpTIMOUT, EvMdNOINTR, NULL);
    dev_card_sw_timeout_event = event_handle;
    if (event_handle == -1) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0xB8);
        card_server_exit(1);
    }
    event_handle = card_server_OpenEvent(SwCARD, EvSpNEW, EvMdNOINTR, NULL);
    dev_card_sw_new_event = event_handle;
    if (event_handle == -1) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0xBA);
        card_server_exit(1);
    }
    event_handle = card_server_OpenEvent(HwCARD, EvSpIOE, EvMdINTR, card_server_card_dev_event_ioe_handler);
    dev_card_hw_done_event = event_handle;
    if (event_handle == -1) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0xBD);
        card_server_exit(1);
    }
    event_handle = card_server_OpenEvent(HwCARD, EvSpERROR, EvMdINTR, card_server_card_dev_event_error_handler);
    dev_card_hw_error_event = event_handle;
    if (event_handle == -1) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0xBF);
        card_server_exit(1);
    }
    event_handle = card_server_OpenEvent(HwCARD, EvSpTIMOUT, EvMdINTR, card_server_card_dev_event_timeout_handler);
    dev_card_hw_timeout_event = event_handle;
    if (event_handle == -1) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0xC1);
        card_server_exit(1);
    }
    event_handle = card_server_OpenEvent(HwCARD, EvSpNEW, EvMdINTR, card_server_card_dev_event_new_handler);
    dev_card_hw_new_event = event_handle;
    if (event_handle == -1) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0xC3);
        card_server_exit(1);
    }
    card_server_ExitCriticalSection();
    if (card_server_EnableEvent(dev_card_sw_done_event) == 0) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0xCF);
        card_server_exit(1);
    }
    if (card_server_EnableEvent(dev_card_sw_error_event) == 0) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0xD1);
        card_server_exit(1);
    }
    if (card_server_EnableEvent(dev_card_sw_timeout_event) == 0) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0xD3);
        card_server_exit(1);
    }
    if (card_server_EnableEvent(dev_card_sw_new_event) == 0) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0xD5);
        card_server_exit(1);
    }
    if (card_server_EnableEvent(dev_card_hw_done_event) == 0) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0xD7);
        card_server_exit(1);
    }
    if (card_server_EnableEvent(dev_card_hw_error_event) == 0) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0xD9);
        card_server_exit(1);
    }
    if (card_server_EnableEvent(dev_card_hw_timeout_event) == 0) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0xDB);
        card_server_exit(1);
    }
    if (card_server_EnableEvent(dev_card_hw_new_event) == 0) {
        card_server_printf(card_server_assert_format, dev_server_filename, 0xDD);
        card_server_exit(1);
    }
}
