#include "town/player/initialize_record_with_handler_table_api.h"
#include "common.h"
#include "town/player.h"
#include "shared/sprite_frame_state.h"
#include "town/player/record.h"
#include "shared/direction.h"





/* Count the player's timer down; when it runs out, call stand_player_and_schedule_mode_dispatch and face a quarter
 * turn. */
void face_player_quarter_turn_on_timeout(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    player->timer--;
    if (player->timer <= 0) {
        stand_player_and_schedule_mode_dispatch(player, position, sprite);
        player->facing = ANGLE_QUARTER_TURN;
    }
}
