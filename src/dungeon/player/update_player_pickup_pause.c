#include "shared/dungeon_actor_callbacks.h"
#include "shared/game_state.h"
#include "common.h"
#include "shared/game_work.h"
#include "dungeon/player.h"
#include "dungeon/player/action_handlers_data.h"

/* Waits for a countdown or global state change before resetting the object's handler. */
void update_player_pickup_pause(PlayerRecord *player, ObjectPosition *unused_position,
                                SpriteFrameState *unused_sprite, ActorRecord *unused_actor) {
    GameWork *shared_data = &g_game_work;
    u8 state = player->actor.action_phase;
    switch (state) {
    case 0:
        player->actor.action_timer = 0x10;
        player->actor.action_phase++;
        break;
    case 1:
        player->actor.action_timer--;
        if ((s16)player->actor.action_timer >= 0) {
            if (shared_data->pressed_buttons == 0) {
                return;
            }
            if (GAME_STATE->dungeon_mode_state == state) {
                return;
            }
        }
        player->unk_124 = 0;
        player->actor.action_callback.player_handler = handle_player_input;
        break;
    }
}
