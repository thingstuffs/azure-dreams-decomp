/* Recovered retail twin. */
#include "town/player/indexed_action_entries.h"
#include "common.h"
#include "town/player/object_initialization_g00546.h"
#include "town/player/scene_action_setup.h"
#include "shared/object_index_slots.h"
#include "shared/town_handler.h"
#include "town/player/object.h"
#include "town.h"
#include "town/player/state.h"
#include "town/player.h"




/*
 * Selects stopped_target_action_direction_frames, clears both bytes of object slot one and the
 * velocity, and installs tick_countdown_and_initialize_target with count 0x15.
 */
void init_stopped_target_action(TownPlayerRecord *object, struct ObjectPosition *position, struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero((s32 *) stopped_target_action_direction_frames, object, sprite);
    object_index_slots[1].motion_id = 0;
    object_index_slots[1].active = 0;
    object->sub_callback = tick_countdown_and_initialize_target;
    object->timer = 0x15;
    clear_object_velocity(position);
}
