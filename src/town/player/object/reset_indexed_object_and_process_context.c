#include "common.h"
#include "town/player/object_initialization_g00546.h"
#include "shared/town_handler_entries.h"
#include "shared/object_index_slots.h"
#include "m2c_compat.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town/player/object.h"

#include "town/player/object/entity_record_fields.h"                     /* extern */
#include "town/player.h"


/* Clears the object's indexed flag and resets its state before processing the context. */
void reset_indexed_object_and_process_context(TownPlayerRecord *object, ObjectPosition *context, struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(counted_action_handler_table, object, sprite);
    object_index_slots[object->slot].motion_id = 0;
    object->sub_callback = tick_countdown_and_initialize_target;
    object->timer = 6;
    clear_object_velocity((context));
}
