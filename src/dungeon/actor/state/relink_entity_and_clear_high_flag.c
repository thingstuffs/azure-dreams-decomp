#include "common.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/state.h"
#include "dungeon/level.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor/state_ids.h"

#include "dungeon/actor.h"

/* Process an entity and clear its high flag when relinking it into the active list. */
s16 choose_creature_action_unless_blocked(ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *entity,
                  s16 near_range, s16 far_range, s8 *state_out_addr) {

    u16 entity_flags;
    s16 result = select_creature_action_and_target(context, sprite, entity, near_range, far_range, state_out_addr);

    if (result && (result != TURN_CHOICE_MOVE) && (result != TURN_CHOICE_COMBINED) &&
        ((g_dungeon_status.activity_counts.parts.pending_movement_count != 0) ||
         ((g_dungeon_status.flags & (TURN_ACTORS_CHOOSE | TURN_ACTORS_DUE | TURN_PLAYER_STEP)) != 0)) &&
        (move_actor_after_in_turn_order(entity,
                            NODE_BODY(primary_actor_record->creature.previous_actor_header)) != 0)) {
        s16 failure = TURN_CHOICE_BLOCKED;

        entity_flags = entity->creature.action_flags;
        entity_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        entity->creature.action_flags = entity_flags;
        return failure;
    }
    return result;
}

