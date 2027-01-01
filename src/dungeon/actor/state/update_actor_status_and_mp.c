#include "shared/actor_status_flags.h"
#include "shared/game_state.h"
#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/sys_flags.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor/state.h"
#include "dungeon/actor.h"

#include "dungeon/actor/spend_actor_mp_api.h"
#include "shared/action_log_codes.h"
#include "shared/monster_ids.h"

/* Outside turn selection and preparation, consume pending turns and clear the pending action. Skip status ticks and
 * species MP costs in scripted scenes. */
void update_actor_status_and_mp(ActorRecord *entity) {
    s8 updates_left;
    u8 entity_type;

    entity->creature.movement_queue_state &= PATH_LENGTH_MASK;
    if (!(g_dungeon_status.flags & (TURN_ACTORS_CHOOSE | TURN_ACTORS_DUE))) {
        if (entity->creature.pending_turn_updates != 0) {
            do {
                if (!(GAME_STATE->log.head.flags & LOG_SCRIPTED_SCENE)) {
                    if (!(entity->creature.state_flags & ACTOR_MP_EMPTY)) {
                        entity_type = entity->creature.species;
                        if (entity_type < MONSTER_SALAMAN || entity_type == MONSTER_KEWNE_FIRST_VISIT) {
                            spend_actor_mp(entity, MP_PER_STEP_OR_WAIT);
                        }
                    }
                    advance_status_timers(entity);
                }
                updates_left = --entity->creature.pending_turn_updates;
            } while (updates_left != 0);
        }
        entity->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        refresh_actor_proximity_state(entity);
    }
}
