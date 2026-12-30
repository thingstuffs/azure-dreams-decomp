#include "common.h"
#include "dungeon/item.h"
#include "dungeon/actor/effect.h"
#include "dungeon/menu.h"
#include "dungeon/system.h"

#include "shared/dungeon_floor.h"
#include "shared/monster_ids.h"

/* Apply the chance-based status and select its success or failure message. */
s32 try_apply_paralysis_effect(ActorRecord *actor, s32 chance, s32 duration) {
    if (roll_paralysis_effect(actor, chance, duration)) {
        display_message_after_actor_name(actor, paralyzed_message);
        if (actor->creature.species == MONSTER_PLAYER) {
            show_hud_status_label(paralysis_status_label);
        }
        return 1;
    }
    display_message_after_actor_name(actor, paralysis_failed_message);
    return 0;
}
