/* Initialize player object counters and fields. */
#include "town/player/object_initialization_g00546.h"
#include "town/player.h"
#include "town/player/object.h"
#include "shared/direction.h"

/* Initialize the object and pass the setup value to the next initialization step. */
void begin_target_init_countdown(TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(target_action_direction_frames, player, sprite);
    town_action_reset_byte[0] = 0;
    player->sub_callback = &tick_countdown_and_initialize_target;
    player->facing = 0;
    player->timer = 4;
    clear_object_velocity((position));
}

/* Initialize the object's state and run the follow-up setup. */
void begin_target_action_update(TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite) {
    dispatch_selected_entry_if_nonzero(target_action_direction_frames, player, sprite);
    town_action_reset_byte[0] = 0;
    player->facing = ANGLE_HALF_TURN;
    player->sub_callback = &tick_countdown_and_initialize_target;
    player->timer = 4;
    clear_object_velocity((position));
}
