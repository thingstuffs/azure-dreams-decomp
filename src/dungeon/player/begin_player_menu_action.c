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

extern void *dungeon_menu_action_state[];

/* Initialize the actor action state or signal that the action is blocked. */
void begin_player_menu_action(ActorRecord *actor, ObjectPosition *unused_1, SpriteFrameState *unused_2, void *action_value) {
    if (!(GAME_STATE->log.head.flags & 1)) {
        if (dungeon_floor_flags & 0x200000) {
            if ((g_game_work.pressed_buttons) & 0x80) {
                play_sound_if_enabled(0x506);
                return;
            }
        } else {
            actor->action_id = 0x19;
            play_sound_if_enabled(0x514);
            dungeon_menu_action_state[0] = action_value;
            actor->action_phase = 0;
            actor->unk_8C.word = 0;
            selected_item_record_alias.request = 0;
            dungeon_floor_flags |= 0x2000;
        }
    }
}
