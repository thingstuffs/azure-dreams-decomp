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
#include "dungeon/level/floor_flags.h"
#include "shared/action_log_codes.h"
#include "shared/audio_commands.h"

/* Outside playback, save the menu opener and hide the map. If menus are blocked, sound refusal only on a new Square
 * press. */
void begin_player_menu_action(ActorRecord *actor, ObjectPosition *unused_position, SpriteFrameState *unused_sprite,
                              struct ObjectNodeHeader *(*open)(struct ObjectNodeHeader *owner, s32 argument)) {
    if (!(GAME_STATE->log.head.flags & LOG_PLAYBACK)) {
        if (dungeon_floor_flags & FLOOR_MENU_BLOCKED) {
            if (g_game_work.controller.pressed & PAD_SQUARE) {
                play_sound_if_enabled(AUDIO_REFUSED);
                return;
            }
        } else {
            actor->action_id = PLAYER_STATE_MENU;
            play_sound_if_enabled(AUDIO_ACCEPT);
            dungeon_menu_action_state.open = open;
            actor->action_phase = 0;
            actor->action_callback.handler = NULL;
            selected_item_record_alias.request = MENU_REQUEST_NONE;
            dungeon_floor_flags |= FLOOR_MAP_VIEW_HIDDEN;
        }
    }
}
