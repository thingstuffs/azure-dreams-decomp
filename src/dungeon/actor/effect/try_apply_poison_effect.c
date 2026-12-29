#include "common.h"
#include "dungeon/item.h"
#include "dungeon/actor/effect.h"
#include "dungeon/menu.h"
#include "dungeon/system.h"
#include "dungeon/actor/state.h"

#include "shared/dungeon_floor.h"
#include "shared/monster_ids.h"

/* Tries to poison the target and shows whether it worked. Returns 1 on success, else 0. */
s32 try_apply_poison_effect(ActorRecord *target, s16 chance, s16 duration) {
    if (roll_poison_effect(target, chance, duration) != 0) {
        display_message_after_actor_name(target, poisoned_message);
        if (target->creature.species == MONSTER_PLAYER) {
            show_hud_status_label(poison_status_label[0]);
        }
        return 1;
    }

    display_message_after_actor_name(target, poison_failed_message);
    return 0;
}
