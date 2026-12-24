#include "shared/entity.h"
#include "common.h"
#include "dungeon/monster/kid.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/monster/block.h"
#include "shared/dungeon_status.h"

#include "dungeon/player/object/action_state.h"

/* Initializes entity state and conditionally increments the dungeon count. */
void wait_to_begin_monster_replacement(ActorRecord *entity_data, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *actor)
{
    s32 kind = MONSTER_STATE_REPLACEMENT;

    actor->movement_queue_state &= PATH_LENGTH_MASK;
    entity_data->action_callback.handler = wait_to_begin_monster_replacement;
    entity_data->action_id = kind;
    entity_data->action_phase = 0;
    actor->pending_turn_updates = 0;
    if (!(g_dungeon_status.flags & TURN_ACTORS_CHOOSE) && (has_pending_dungeon_activity(actor) == 0)) {
        entity_data->action_callback.handler = 0;
        entity_data->action_id = kind;
        entity_data->action_phase = 0;
        actor_action_reset_value = 0;
        g_dungeon_status.activity_counts.parts.pending_action_count++;
    }
}
