#include "town/player/indexed_action_entries.h"
#include "town/player/position_handlers.h"
#include "common.h"
#include "engine/script.h"
#include "shared/town_object.h"
#include "town.h"
#include "town/player.h"
#include "shared/sprite_frame_state.h"
void initialize_target_and_handler_table();

/* Check the record, tick its countdown, and dispatch the appropriate handler. */
void advance_timed_script_controller(TownPlayerRecord *player, ObjectPosition *position, SpriteFrameState *sprite, s32 check_arg) {
    if (service_script_controller() == 0) {
        player->timer--;
        if ((s16)player->timer > 0) {
            return;
        }
        if (player->direction_frames == flagged_action_direction_frames) {
            init_flagged_entity_action(player, position, sprite);
            return;
        }
    }
    initialize_target_and_handler_table(player, position, sprite);
}
