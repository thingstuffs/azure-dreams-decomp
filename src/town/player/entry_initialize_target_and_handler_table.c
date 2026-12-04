#include "town/player/indexed_action_entries.h"
#include "town/player/position_handlers.h"
#include "common.h"
#include "m2c_compat.h"
#include "records/Rec_func_80097D54_arg0.h"
#include "engine/script.h"
#include "shared/town_object.h"
#include "town.h"
#include "town/player.h"
#include "shared/sprite_frame_state.h"
void initialize_target_and_handler_table();    /* extern */

/* Check the record, tick its countdown, and dispatch the appropriate handler. */
void advance_timed_script_controller(TownPlayerRecord *record, ObjectPosition *call_arg_1, SpriteFrameState *call_arg_2, s32 check_arg) {
    u16 countdown;

    if (service_script_controller() == 0) {
        countdown = record->timer - 1;
        record->timer = countdown;
        if ((countdown << 0x10) > 0) {
            return;
        }
        if (record->direction_frames == D_800CFFF0) {
            init_flagged_entity_action(record, call_arg_1, call_arg_2);
            return;
        }
    }
    initialize_target_and_handler_table(record, call_arg_1, call_arg_2);
}
