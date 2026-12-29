#include "common.h"
#include "dungeon/effect/sprite.h"
#include "shared/entity.h"
#include "dungeon/effect/screen.h"



#include "dungeon/actor.h"
#include "dungeon/effect.h"
#include "shared/actor_property_flags.h"

/* Heals the target completely (the cap brings the 512 HP down to what is missing) and shows the amount, unless a
 * mirror status or shield of the target catches the spell. */
void add_hp_delta_and_show_popup(ActorRecord *target, s32 unused, ActorRecord *source) {
    if (try_reflect_spell_with_mirror(target, ACTOR_ELEMENT_WATER, source) == 0) {
        target->creature.hp_delta += 0x200;
        cap_hp_delta_at_max_hp(target);
        create_actor_value_popup(POPUP_FLASHING | POPUP_PALETTE_HEAL_OR_EGG, target, target->creature.hp_delta,
                                 POPUP_SHRINK_OUT);
        apply_actor_hp_delta(target);
    }
}
