#include "common.h"
#include "engine/graphics.h"
#include "slus/display_commands.h"

/* Sets or clears semi-transparency in every display command up to the last one of the list; a shaded quad takes two
 * records. */
void set_display_chain_semi_transparency(DisplayCommand *record, s32 enable_semi_trans) {
    DisplayCommand *next_record = record;
    u8 command_code;

    if (record == NULL) {
        return;
    }
    do {
        record = next_record;
        if (enable_semi_trans != 0) {
            command_code = record->code;
            command_code |= GPU_CODE_SEMI_TRANS;
            record->code = command_code;
        } else {
            command_code = record->code;
            command_code &= ~GPU_CODE_SEMI_TRANS;
            record->code = command_code;
        }
        command_code = record->code;
        command_code &= GPU_PRIMITIVE_MASK;
        if (command_code == GPU_POLY_G4) {
            next_record = record + DISPLAY_SHADED_SLOTS;
        } else {
            next_record = record + 1;
        }
    } while ((record->flags & DISPLAY_LAST) == 0);
}
