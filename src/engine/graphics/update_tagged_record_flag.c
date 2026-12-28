#include "common.h"
#include "engine/graphics.h"
#include "slus/display_commands.h"

/* Sets or clears status bit 0x2 in each variable-size record through the end marker. */
void set_display_chain_semi_transparency(DisplayCommand *record, s32 set_status_bit) {
    DisplayCommand *next_record = record;
    u8 record_flags;

    if (record == 0) {
        return;
    }
    do {
        record = next_record;
        if (set_status_bit != 0) {
            record_flags = record->code;
            record_flags |= GPU_CODE_SEMI_TRANS;
            record->code = record_flags;
        } else {
            record_flags = record->code;
            record_flags &= ~GPU_CODE_SEMI_TRANS;
            record->code = record_flags;
        }
        record_flags = record->code;
        record_flags &= 0xFC;
        if (record_flags == GPU_POLY_G4) {
            next_record = record + 2;
        } else {
            next_record = record + 1;
        }
    } while ((record->flags & DISPLAY_LAST) == 0);
}
