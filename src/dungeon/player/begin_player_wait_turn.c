#include "shared/game_state.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/player.h"
#include "dungeon/player/input.h"
#include "dungeon/system.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/item.h"
#include "engine/graphics.h"
#include "dungeon/player/familiar_frames.h"
#include "shared/pad_state.h"
#include "dungeon/player/action_handlers_data.h"
#include "shared/action_log_codes.h"

/* Log a wait and select carry or wait frames. Enable fast turns on restore or when Circle is held and fast turns
 * are allowed. */
void begin_player_wait_turn(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                            ActorRecord *actor) {
    u8 *direction_table;
    ActorRecord *entity_arg;
    GameWork *game_work;

    body->action_id = PLAYER_STATE_WAIT_TURN;
    game_work = &g_game_work;
    body->action_phase = 0;
    body->action_callback.handler = NULL;
    if ((GAME_STATE->log.head.flags & LOG_RESTORE) ||
        ((game_work->controller.held & PAD_CIRCLE) && check_fast_turn_allowed() != 0)) {
        g_dungeon_status.flags |= TURN_FAST;
    }
    entity_arg = actor;
    append_packed_action_record(entity_arg, LOG_ACTION_WAIT, 0, 0);

    if (actor->creature.state_flags & ACTOR_CARRYING) {

        direction_table = player_carry_frames;
    } else {

        direction_table = player_wait_frames;
    }
    sprite->frameTable = direction_table;

    set_sprite_animation_frame(sprite, direction_table[VIEW_DIRECTION(actor->creature.facing)], 0, PLAYER_SPRITE_SLOT);
}
