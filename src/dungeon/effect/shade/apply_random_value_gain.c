#include "common.h"
#include "dungeon/effect/shade.h"
#include "dungeon/effect.h"

#include "dungeon/effect/screen.h"
#include "dungeon/actor.h"
#include "dungeon/system.h"
#include "shared/actor_property_flags.h"

/* Heals the target by a random amount from the given value, half more when its HP is odd, unless a mirror or shield
 * catches the spell. */
void apply_large_random_wind_hp_gain(ActorRecord *target, s32 amount_param, ActorRecord *source)
{
    s32 base_amount;
    s32 adjusted_amount;

    if (try_reflect_spell_with_mirror(target, ACTOR_ELEMENT_WIND, source) == 0) {
        base_amount = get_random_scaled_value(amount_param & 0xFF) + 0x10;
        adjusted_amount = base_amount;
        if (target->creature.hp & 1) {
            adjusted_amount = base_amount + ((s16)base_amount >> 1);
        }
        target->creature.hp_delta += adjusted_amount;
        cap_hp_delta_at_max_hp(target);
        base_amount = POPUP_FLASHING | 4;
        create_actor_value_popup(base_amount, target, target->creature.hp_delta, 1);
        apply_actor_hp_delta(target);
    }
}
