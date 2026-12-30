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

/* Pass the turn and try to log a wait. Restores are fast. Circle speeds up play outside scripts and playback if
 * menus are allowed and no awake enemy with MP is within four tiles. */
void begin_player_wait(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite,
                       ActorRecord *actor) {
    s32 action = 0x33;
    ActorRecord *log_actor;

    body->action_id = action;
    body->action_phase = 0;
    body->action_callback.handler = NULL;
    log_actor = actor;

    if ((GAME_STATE->log.head.flags & LOG_RESTORE) ||
        ((g_game_work.controller.held & PAD_CIRCLE) && check_fast_turn_allowed())) {
        g_dungeon_status.flags |= TURN_FAST;
    }
    append_packed_action_record(log_actor, LOG_ACTION_WAIT, 0, 0);
}
