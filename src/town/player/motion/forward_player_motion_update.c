#include "town/player/initialize_record_with_handler_table_api.h"
#include "common.h"
#include "town/player/motion.h"
#include "shared/sprite_frame_state.h"


/* Forward the object and values to stand_player_and_schedule_mode_dispatch. */
void forward_player_motion_update(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    stand_player_and_schedule_mode_dispatch(player, position, sprite);
}
