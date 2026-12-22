#include "common.h"
#include "frontend/libcard/format_operation.h"
#include "frontend/libcard.h"
#include "main/data.h"



/* Decrement the record's countdown and switch its handler when it becomes negative. */
void card_boot_wait_before_formatting_card(CardFormatOperationBody *operation) {
    operation->format_countdown--;
    if (operation->format_countdown < 0) {
        NODE_HEADER(operation)->update_callback = card_boot_format_card_with_retry;
    }
}
