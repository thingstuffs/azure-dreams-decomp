#include "common.h"
#include "dungeon/item.h"
#include "dungeon/actor/effect.h"
#include "dungeon/menu.h"
#include "dungeon/system.h"

#include "dungeon/data.h"
#include "shared/actor_status_flags.h"

/* Attempt to apply a status effect and display the result. */
s32 try_apply_blind_effect(ActorRecord *entity, s16 chance, s16 effect_value) {
    if (roll_blind_effect(entity, chance, effect_value) != 0) {
        adjust_source_value_and_finalize(entity, blinded_message);
        if (entity->species == 0) {
            wrap_position_and_set_state_value(blind_status_label);
        }
        return 1;
    }
    if ((entity->flags1C & ACTOR_BLIND) == 0) {
        adjust_source_value_and_finalize(entity, blind_failed_message);
    }
    return 0;
}
