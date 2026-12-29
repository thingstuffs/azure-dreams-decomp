#include "common.h"
#include "town/menu.h"
#include "town/menu/catalog.h"




/* Runs the phase's first handler, works out the selected entry from page, column and row, then runs the phase's
 * second handler. */
void update_catalog(CatalogDisplay *display) {
    void (*initial_handler)(CatalogDisplay *);
    s8 column_bits;
    u8 packed_code;
    u8 code_bits;
    u16 below_limit;

    initial_handler = catalog_initial_state_callbacks[display->phase];
    initial_handler(display);
    code_bits = display->page_index;
    column_bits = display->column_index;
    packed_code = display->row_index;
    code_bits <<= 4;
    column_bits <<= 3;
    code_bits += column_bits;
    packed_code += code_bits;
    code_bits = packed_code & 0xFF;
    display->selected_entry = packed_code;
    below_limit = code_bits < 0x38U;
    if (below_limit == 0) {
        display->selected_entry = 0x31;
    } else {
        below_limit = code_bits < 0x31U;
        if (below_limit == 0) {
            display->selected_entry = 0x30;
        }
    }
    catalog_callbacks[display->phase](display);
}

