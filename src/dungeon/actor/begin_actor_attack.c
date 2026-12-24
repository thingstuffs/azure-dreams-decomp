#include "common.h"
#include "dungeon/system/random.h"
#include "shared/dungeon_status.h"
#include "dungeon/system.h"
#include "dungeon/item.h"
#include "dungeon/level.h"
#include "dungeon/actor.h"
#include "shared/actor_status_flags.h"
#include "dungeon/effect/screen.h"
#include "dungeon/player/action_handlers_data.h"
#include "shared/action_log_codes.h"

typedef struct Ent Ent;
typedef struct Pos Pos;

/* Reset the entity state and initialize the active dungeon actor. */
s16 begin_actor_attack(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor) {
    body->action_state_flags |= PLAYER_ATTACK_JOINABLE;
    prepare_directional_attack(actor, sprite, actor->facing, 1, 0);
    if (actor->flags1C & ACTOR_CONFUSED) {
        actor->facing = actor->facing + (generate_random_value() & 0xE00);
    }
    body->action_id = PLAYER_STATE_FROG_ATTACK;
    body->action_phase = 0;
    body->action_callback.handler = 0;
    g_dungeon_status.active_actor = actor;
    body->action_data.halves.high = 0;
    process_unflagged_linked_entries_alt(actor->next_actor_header);
    append_packed_action_record(actor, LOG_ACTION_ATTACK, 0, 0);
    if (check_action_available_without_nearby_actor() != 0) {
        g_dungeon_status.flags |= TURN_FAST;
    }
    return 0;
}
