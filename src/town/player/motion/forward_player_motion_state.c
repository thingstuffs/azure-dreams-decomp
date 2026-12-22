#include "town/player/initialize_record_with_handler_table_api.h"
#include "common.h"
#include "town/player/scene_action_setup.h"
#include "town/player/motion.h"
#include "shared/sprite_frame_state.h"
#include "town/player/state.h"


/* Forward the state, value, and mode to initialize_record_with_handler_table. */
void forward_player_motion_state(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    initialize_record_with_handler_table(player, position, sprite);
}
