#include "common.h"
#include "dungeon/item.h"
#include "dungeon/actor/effect.h"
#include "dungeon/menu.h"
#include "dungeon/system.h"

#include "dungeon/data.h"
#include "shared/actor_status_flags.h"
#include "shared/monster_ids.h"

/* Tries to blind the target and shows the result; returns 1 on success. An already blind target gets no failure
 * message. */
s32 try_apply_blind_effect(ActorRecord *entity, s16 chance, s16 duration) {
    if (roll_blind_effect(entity, chance, duration) != 0) {
        display_message_after_actor_name(entity, blinded_message);
        if (entity->creature.species == MONSTER_PLAYER) {
            show_hud_status_label(blind_status_label);
        }
        return 1;
    }
    if ((entity->creature.state_flags & ACTOR_BLIND) == 0) {
        display_message_after_actor_name(entity, blind_failed_message);
    }
    return 0;
}
