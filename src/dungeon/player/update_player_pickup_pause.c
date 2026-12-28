#include "shared/dungeon_actor_callbacks.h"
#include "shared/game_state.h"
#include "common.h"
#include "shared/game_work.h"
#include "dungeon/player.h"
#include "dungeon/player/action_handlers_data.h"
#include "shared/dungeon_floor.h"

/* ActorRecord.action_phase of the pause after a pickup. */
enum PlayerPickupPhase {
    PLAYER_PICKUP_BEGIN = 0, /* set the ticks */
    PLAYER_PICKUP_WAIT = 1, /* wait 17 ticks; a button ends the wait sooner, except on the first visit */
};

/* Pauses after a pickup for a short countdown, then returns control; a button press ends the pause early, except on
 * the first visit. */
void update_player_pickup_pause(PlayerRecord *player, ObjectPosition *unused_position,
                                SpriteFrameState *unused_sprite, ActorRecord *unused_actor) {
    GameWork *shared_data = &g_game_work;
    u8 state = player->actor.action_phase;
    switch (state) {
    case PLAYER_PICKUP_BEGIN:
        player->actor.action_timer = 0x10;
        player->actor.action_phase++;
        break;
    case PLAYER_PICKUP_WAIT:
        player->actor.action_timer--;
        if (player->actor.action_timer >= 0) {
            if (shared_data->pressed_buttons == 0) {
                return;
            }
            if (GAME_STATE->dungeon_mode_state == DUNGEON_MODE_FIRST_VISIT) {
                return;
            }
        }
        player->carried_or_pushed_object = 0;
        player->actor.action_callback.player_handler = handle_player_input;
        break;
    }
}
