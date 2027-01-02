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
#include "shared/direction.h"

typedef struct Ent Ent;
typedef struct Pos Pos;

/* Starts the frog's attack: aims it, records it and makes Koh the active actor.
 * BUG: a confused Koh turns at random for the aim and once more here for the leap, so the frog can leap one way while
 * a monster in the other direction, that of the aim, loses hit points. */
s16 begin_player_frog_attack(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                             ActorRecord *actor) {
    body->action_state_flags |= PLAYER_ATTACK_JOINABLE;
    prepare_directional_attack(actor, sprite, actor->creature.facing, ATTACK_ADJACENT_TILE, NULL);
    if (actor->creature.state_flags & ACTOR_CONFUSED) {
        actor->creature.facing += generate_random_value() & ANGLE_OCTANT_MASK;
    }
    body->action_id = PLAYER_STATE_FROG_ATTACK;
    body->action_phase = 0;
    body->action_callback.handler = NULL;
    g_dungeon_status.active_actor = actor;
    body->action_data.halves.high = 0;
    advance_party_turn_fractions(actor->creature.next_actor_header);
    append_packed_action_record(actor, LOG_ACTION_ATTACK, 0, 0);
    if (check_fast_turn_allowed() != 0) {
        g_dungeon_status.flags |= TURN_FAST;
    }
    return 0;
}
