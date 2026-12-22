#include "common.h"
#include "town/player/object_initialization_g00546.h"
#include "shared/town_handler_entries.h"
#include "shared/object_index_slots.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "town/player/object.h"

#include "town/player/object/entity_record_fields.h"
#include "town/player.h"


/* Clears the object's indexed flag and resets its state before processing the context. */
void reset_indexed_object_and_process_context(TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(counted_action_handler_table, player, sprite);
    object_index_slots[player->slot].motion_id = 0;
    player->sub_callback = tick_countdown_and_initialize_target;
    player->timer = 6;
    clear_object_velocity((position));
}
