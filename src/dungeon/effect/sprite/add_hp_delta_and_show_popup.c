#include "common.h"
#include "dungeon/effect/sprite.h"
#include "shared/entity.h"
#include "dungeon/effect/screen.h"



#include "dungeon/actor.h"
#include "dungeon/effect.h"
#include "shared/actor_property_flags.h"

/* Heals the target completely (the cap brings the 512 HP down to what is missing) and shows the amount, unless its item answers the effect. */
void add_hp_delta_and_show_popup(ActorRecord *target, s32 unused, ActorRecord *source) {
    if (try_trigger_target_record_effect(target, ACTOR_ELEMENT_WATER, source) == 0) {
        target->hp_delta += 0x200;
        cap_pending_actor_value_delta(target);
        create_actor_value_popup(POPUP_FLASHING | 4, target, target->hp_delta, 1);
        apply_clamped_actor_value_delta(target);
    }
}
