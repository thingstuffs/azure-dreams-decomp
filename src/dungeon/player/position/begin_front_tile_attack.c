#include "common.h"
#include "shared/game_state.h"
#include "shared/dungeon_height_query.h"
#include "shared/entity.h"
#include "shared/sys_flags.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/player/position.h"
#include "dungeon/system.h"
#include "dungeon/item.h"
#include "dungeon/level.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "dungeon/effect/screen.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "shared/action_log_codes.h"
#include "shared/direction.h"
typedef struct Ent Ent;

typedef long long s64;

ActorRecord *find_eligible_actor_at_tile_and_height(ActorRecord *actor, s32 x, s32 y_in, s16 height);

/* Selects a target in the facing direction and initializes the entity action state. */
s16 begin_front_tile_attack(PlayerRecord *player, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 direction;
    ActorRecord *target;

    direction = FACING_DIRECTION(actor->facing);
    if (check_diagonal_side_height(direction, sprite->tile_x, sprite->tile_y,
        actor->ground_height - HEIGHT_STEP) != 0) {
        target = find_eligible_actor_at_tile_and_height(actor, (sprite->tile_x
            + (u16)dir_step_x[direction]) & 0xFFFF, (sprite->tile_y
            + (u16)dir_step_y[direction]) & 0xFFFF, actor->ground_height);
        actor->target = target;
        if (!(GAME_STATE->log.head.flags & LOG_PLAYBACK) && (target != 0)
            && (target->flags14 & ACTOR_PARTY_MEMBER)
            && (GAME_STATE->options.toggle_flags & 1) && !(actor->flags1C & (ACTOR_BLIND | ACTOR_CONFUSED))) {
            actor->target = NULL;
            return 0;
        }
        prepare_directional_attack(actor, sprite, actor->facing, 1, 0);
    } else {
        actor->target = NULL;
    }
    player->actor.action_id = ACTOR_STATE_ATTACK;
    player->actor.action_phase = 0;
    player->actor.action_callback.handler = 0;
    g_dungeon_status.active_actor = actor;
    player->actor.action_data.halves.high = 0;
    player->actor.action_state_flags = (player->actor.action_state_flags | PLAYER_ATTACK_JOINABLE) & ~PLAYER_ATTACK_JOINED;
    g_dungeon_status.flags |= TURN_PLAYER_ATTACK;
    process_unflagged_linked_entries_alt(actor->next_actor_header);
    append_packed_action_record(actor, LOG_ACTION_ATTACK, 0, 0);
    if (check_action_available_without_nearby_actor() != 0) {
        g_dungeon_status.flags |= TURN_FAST;
    }
    player->actor.action_timer = 6;
    player->special_attack = 0;
    return 0;
}
