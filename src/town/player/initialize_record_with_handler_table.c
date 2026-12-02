#include "common.h"
struct TownPlayerRecord;
#include "shared/action_handler_tables_data.h"
#include "town/player.h"
#include "town/player/handler_reset_data.h"
#include "shared/sprite_frame_state.h"


#include "town/player/initialize_record_with_handler_table_api.h"
#include "town/player/object.h"
#include "shared/town_handler.h"

/* Initialize the record, assign its handler table, and clear the first flag. */
void initialize_record_with_handler_table(TownPlayerRecord *record_arg, ObjectPosition *position, SpriteFrameState *sprite) {
    clear_object_velocity(position);
    dispatch_selected_entry_if_nonzero(town_scene_record_handlers, record_arg, sprite);
    record_arg->sub_callback = dispatch_state_callback_by_mode;
    player_handler_reset_byte = 0;
}
