#include "common.h"
#include "shared/game_state.h"
#include "shared/sys_flags.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "dungeon/menu/state.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "dungeon/player.h"
#include "dungeon/system.h"
#include "shared/pad_state.h"
#include "dungeon/player/action_handlers_data.h"

/* Initialize the actor action state or signal that the action is blocked. */
void begin_player_menu_action(ActorRecord *actor, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, void *action_value) {
    if (!(GAME_STATE->log.head.flags & 1)) {
        if (dungeon_floor_flags & 0x200000) {
            if (g_game_work.pressed_buttons & PAD_SQUARE) {
                play_sound_if_enabled(0x506);
                return;
            }
        } else {
            actor->action_id = PLAYER_STATE_MENU;
            play_sound_if_enabled(0x514);
            dungeon_menu_action_state.open = action_value;
            actor->action_phase = 0;
            actor->action_callback.handler = 0;
            selected_item_record_alias.request = 0;
            dungeon_floor_flags |= 0x2000;
        }
    }
}
