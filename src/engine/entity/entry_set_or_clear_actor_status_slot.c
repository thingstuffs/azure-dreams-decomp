#include "common.h"
#include "shared/game_state.h"
#include "dungeon/actor/status.h"
#include "shared/actor_status.h"
#include "shared/entity.h"


#include "shared/sys_flags.h"
#include "engine/entity.h"
#include "engine/util.h"
#include "shared/action_log_codes.h"
#include "shared/actor_status_ids.h"


/* Remove type 0x1B and replay the remaining slots with global flag bit 1 set. */
void replay_actor_status_slots(ActorRecord *actor)
{
    ActorStatusSlot saved_slots[ACTOR_STATUS_SLOT_COUNT];
    s32 initial_type = STATUS_NO_TILE_OCCUPANCY;
    s32 slot_index;
    u16 saved_flags;

    saved_flags = GAME_STATE->log.head.flags;
    GAME_STATE->log.head.flags = saved_flags | LOG_RESTORE;
    take_status_slot_value(actor, initial_type);
    slot_index = 0;

    for (; slot_index < ACTOR_STATUS_SLOT_COUNT; slot_index++) {
        saved_slots[slot_index] = actor->creature.status[slot_index];
        if (saved_slots[slot_index].type != STATUS_NONE) {
            take_status_slot_value(actor, saved_slots[slot_index].type);
        }
    }

    for (slot_index = 0; slot_index < ACTOR_STATUS_SLOT_COUNT; slot_index++) {
        if (saved_slots[slot_index].type != STATUS_NONE) {
            set_or_clear_actor_status_slot(actor, saved_slots[slot_index].type, saved_slots[slot_index].timer);
        }
    }

    system_update_flags = saved_flags;
}
