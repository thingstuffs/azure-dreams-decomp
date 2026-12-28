#include "common.h"
#include "shared/game_state.h"
#include "shared/sys_flags.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor.h"
#include "dungeon/system.h"
#include "dungeon/item.h"
#include "shared/pad_state.h"
#include "shared/action_log_codes.h"

/* Passes the player's turn and logs a wait. The turn is fast during a restore, or with Circle held and no monster
 * near. */
void begin_player_wait(ActorRecord *object, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *target) {
    s32 action = 0x33;
    void *saved_target;

    object->action_id = action;
    object->action_phase = 0;
    object->action_callback.handler = 0;
    saved_target = target;

    if ((GAME_STATE->log.head.flags & LOG_RESTORE) || ((g_game_work.buttons & PAD_CIRCLE) && check_fast_turn_allowed())) {
        g_dungeon_status.flags |= TURN_FAST;
    }
    append_packed_action_record(saved_target, LOG_ACTION_WAIT, 0, 0);
}
