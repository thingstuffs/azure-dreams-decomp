#include "dungeon/actor/status.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "m2c_compat.h"
#include "dungeon/item.h"
#include "dungeon/menu.h"
#include "dungeon/system.h"
#include "dungeon/actor.h"

#include "shared/dungeon_floor.h"

/* Attempts action 6 when the entity passes its state and threshold checks. */
s32 attempt_action_six_if_eligible(ActorRecord *entity, s16 threshold, s8 action_arg) {
    s16 remainder;
    s32 sample;
    u8 state_byte;

    if ((entity->species != 0) && ((entity->abilities[0].id || entity->abilities[1].id) || (entity->abilities[2].id != 0))) {
        state_byte = entity->abilities[2].id;
        if ((entity->abilities[0].id + entity->abilities[1].id + state_byte) != 0) {
            sample = generate_random_value() & 0xFFFF;
            if (entity->luck != 0) {
                remainder = sample % entity->luck;
            } else {
                remainder = 0;
            }
            if ((remainder < threshold || threshold == 0xFF) && (s16)set_or_clear_actor_status_slot(entity, STATUS_MAGIC_BIND, action_arg) >= 0) {
                adjust_source_value_and_finalize(entity, magic_bind_applied_message);
                if (entity->species == 0) {
                    wrap_position_and_set_state_value(magic_bind_status_label);
                }
                return 1;
            }
        }
    }
    if (entity->flags14 & ACTOR_PARTY_MEMBER) {
        adjust_source_value_and_finalize(entity, magic_bind_failed_message);
    }
    return 0;
}
