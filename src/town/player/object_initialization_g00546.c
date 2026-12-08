/* Initialize player object counters and fields. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - PD:town/engine:800D01E0. */
#include "town/player/object_initialization_g00546.h"
#include "town/player.h"
#include "town/player/object.h"

/* Initialize the object and pass the setup value to the next initialization step. */
void begin_target_init_countdown(TownPlayerRecord *object, ObjectPosition *setupValue, struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(target_action_direction_frames, object, sprite);
    town_action_reset_byte[0] = 0;
    object->sub_callback = &tick_countdown_and_initialize_target;
    object->facing = 0;
    object->timer = 4;
    clear_object_velocity((setupValue));
}

/* Initialize the object's state and run the follow-up setup. */
void begin_target_action_update(TownPlayerRecord *object, ObjectPosition *setupContext, struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(target_action_direction_frames, object, sprite);
    town_action_reset_byte[0] = 0;
    object->facing = 0x800;
    object->sub_callback = &tick_countdown_and_initialize_target;
    object->timer = 4;
    clear_object_velocity((setupContext));
}
