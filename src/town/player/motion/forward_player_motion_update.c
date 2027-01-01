#include "common.h"
#include "shared/sprite_frame_state.h"
#include "town/player/motion.h"
#include "town/player/stand_player_and_schedule_mode_dispatch.h"

void forward_player_motion_update(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    stand_player_and_schedule_mode_dispatch(player, position, sprite);
}
