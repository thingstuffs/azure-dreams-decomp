#include "dungeon/actor/status.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "dungeon/item.h"
#include "dungeon/menu.h"
#include "dungeon/system.h"
#include "dungeon/actor.h"

#include "shared/dungeon_floor.h"

/* Tries to bind the magic of a monster that has an ability, by a luck roll against the threshold (255 always).
 * Returns 1 on success. */
s16 try_apply_magic_bind_status(ActorRecord *entity, s16 threshold, s8 action_arg) {
    s16 remainder;
    s32 sample;
    u8 state_byte;

    if ((entity->creature.species != 0) && ((entity->creature.abilities[0].id || entity->creature.abilities[1].id) || (entity->creature.abilities[2].id != 0))) {
        state_byte = entity->creature.abilities[2].id;
        if ((entity->creature.abilities[0].id + entity->creature.abilities[1].id + state_byte) != 0) {
            sample = generate_random_value() & 0xFFFF;
            if (entity->creature.luck != 0) {
                remainder = sample % entity->creature.luck;
            } else {
                remainder = 0;
            }
            if ((remainder < threshold || threshold == 0xFF) && set_or_clear_actor_status_slot(entity, STATUS_MAGIC_BIND, action_arg) >= 0) {
                display_message_after_actor_name(entity, magic_bind_applied_message);
                if (entity->creature.species == 0) {
                    show_hud_status_label(magic_bind_status_label);
                }
                return 1;
            }
        }
    }
    if (entity->creature.property_flags & ACTOR_PARTY_MEMBER) {
        display_message_after_actor_name(entity, magic_bind_failed_message);
    }
    return 0;
}
