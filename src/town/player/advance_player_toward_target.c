#include "shared/town_handler.h"
#include "common.h"
#include "shared/action_handler_tables_data.h"
#include "town/player.h"
#include "shared/entity.h"
#include "town/player/object.h"
#include "town/data.h"
#include "town/player/record.h"



/* Updates motion toward the target and advances the state when the countdown expires. */
#include "town/player_callbacks_api.h"

void advance_player_toward_target(TownPlayerRecord *player, ObjectPosition *motion, struct SpriteFrameState *sprite) {
    s32 target_index;
    s32 *target_bases;
    s32 *target_base;

    target_index = town_player_target_adjustment;
    target_bases = player_target_y_bases;
    target_base = target_bases + target_index;
    motion->velocity_y.v = (s32) ((u32) (player->move_target_y * 0x10000) + (u32) *target_base
        - (u32) motion->y.v) / player->timer;
    player->timer--;
    if (((s16) player->timer * 0x10000) <= 0) {
        motion->y.v = (s32) ((u32) (player->move_target_y * 0x10000) + (u32) *target_base);
        clear_object_velocity(motion);
        player->facing = 0x400;
        player->timer = 0xA;
        dispatch_selected_entry_if_nonzero(town_scene_record_handlers, player, sprite);
        player->sub_callback = forward_player_state_update;
    }
}
