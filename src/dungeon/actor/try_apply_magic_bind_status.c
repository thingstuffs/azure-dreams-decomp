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
#include "shared/monster_ids.h"

/* Tries to bind the magic of a monster that has an ability, by a luck roll against the threshold (255 always).
 * Returns 1 on success. */
s16 try_apply_magic_bind_status(ActorRecord *entity, s16 threshold, s8 duration) {
    s16 remainder;
    s32 sample;
    u8 third_ability_id;

    if ((entity->creature.species != MONSTER_PLAYER) &&
        ((entity->creature.abilities[0].id || entity->creature.abilities[1].id) ||
         (entity->creature.abilities[ACTOR_LAST_ABILITY_SLOT].id != 0))) {
        third_ability_id = entity->creature.abilities[ACTOR_LAST_ABILITY_SLOT].id;
        if ((entity->creature.abilities[0].id + entity->creature.abilities[1].id + third_ability_id) != 0) {
            sample = generate_random_value() & 0xFFFF;
            if (entity->creature.luck != 0) {
                remainder = sample % entity->creature.luck;
            } else {
                remainder = 0;
            }
            if ((remainder < threshold || threshold == 0xFF) &&
                set_or_clear_actor_status_slot(entity, STATUS_MAGIC_BIND, duration) >= 0) {
                display_message_after_actor_name(entity, magic_bind_applied_message);
                if (entity->creature.species == MONSTER_PLAYER) {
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
