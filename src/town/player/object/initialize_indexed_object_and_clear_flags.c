#include "common.h"
#include "shared/object_index_slots.h"
#include "m2c_compat.h"
#include "shared/town_object.h"
#include "town/player/object.h"

#include "town/player/call_the_handler_selects_nonzero_entry_api.h"  /* extern */
#include "town/player/object/entity_record_fields.h"                     /* extern */
#include "town/player.h"

extern s32 player_reset_direction_frames;


/* Initializes the object, assigns its handler table, and clears two global flags. */
void initialize_indexed_object_and_clear_flags(TownPlayerRecord *object, ObjectPosition *setupValue, SpriteFrameState *initializationValue) {
    clear_object_velocity((setupValue));
    dispatch_selected_entry_if_nonzero(&player_reset_direction_frames, object, initializationValue);
    object->sub_callback = dispatch_state_callback_by_mode;
    object_index_slots[1].motion_id = 0;
    object_index_slots[1].active = 0;
}
