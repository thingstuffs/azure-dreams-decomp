#include "shared/dungeon_actor_callbacks.h"
#include "shared/game_state.h"
#include "common.h"
#include "shared/game_work.h"
#include "dungeon/player.h"
#include "dungeon/player/action_handlers_data.h"

/* Waits for a countdown or global state change before resetting the object's handler. */
void update_player_pickup_pause(ActorRecord *object, ObjectPosition *unused_1,
                                SpriteFrameState *unused_2, ActorRecord *unused_3) {
    GameWork *shared_data = &g_game_work;
    u8 state = object->action_phase;
    u16 timer;
    switch (state) {
    case 0:
        object->action_timer = 0x10;
        object->action_phase++;
        break;
    case 1:
        timer = object->action_timer - 1;
        object->action_timer = timer;
        if ((s16)timer >= 0) {
            if ((shared_data->pressed_buttons) == 0) {
                return;
            }
            if (GAME_STATE->dungeon_mode_state == state) {
                return;
            }
        }
        ((PlayerRecord *)object)->unk_124 = 0;
        object->unk_8C.handler = handle_player_input;
        break;
    }
}
