#include "town/player/initialize_record_with_handler_table_api.h"
#include "common.h"
#include "town/player.h"
#include "shared/sprite_frame_state.h"
#include "town/player/record.h"





/* Decrement the countdown, then call initialize_record_with_handler_table and set unk_10 to 0x400 at zero. */
void tick_countdown_and_reset_value(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite) {
    player->timer--;
    if ((s16)player->timer <= 0) {
        initialize_record_with_handler_table(player, position, sprite);
        player->facing = 0x400;
    }
}
