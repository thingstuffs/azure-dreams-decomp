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





/* Reset state, update control flags, and select the entity's directional sprite. */
void begin_player_wait_turn(ActorRecord *state, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *entity) {
    u8 *direction_table;
    void *entity_arg;
    GameWork *flags;
    s32 initial_state;

    initial_state = PLAYER_STATE_WAIT_TURN;
    state->action_id = initial_state;
    flags = &g_game_work;
    state->action_phase = 0;
    state->action_callback.handler = 0;
    if ((GAME_STATE->log.head.flags & LOG_RESTORE) || ((flags->buttons & PAD_CIRCLE) && check_action_available_without_nearby_actor() != 0)) {
        g_dungeon_status.flags |= TURN_FAST;
    }
    entity_arg = entity;
    append_packed_action_record(entity_arg, LOG_ACTION_WAIT, 0, 0);

    if (entity->flags1C & ACTOR_CARRYING) {

        direction_table = player_carry_frames;
    } else {

        direction_table = player_wait_frames;
    }
    sprite->frameTable = direction_table;

    initial_state = VIEW_DIRECTION(entity->facing);
    set_sprite_animation_frame(sprite, direction_table[initial_state], 0, 1);
}
