#include "shared/item_ids.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "engine/entity.h"
#include "shared/monster_ids.h"


/* Recalculates an actor's turn speed, HP and MP limits, base attack and defense, ability levels and resistances from
 * effects and talents. */
void apply_entity_effects(FamiliarRecord *creature)
{
    s32 appearance_talents;
    s32 effect_or_stat;

    {
        s32 scale_flags;

        creature->turn_speed = 0x100;
        scale_flags = creature->talent_flags;
        creature->speed_scale = 0x10;
        if (scale_flags & TALENT_QUICK) {
            s32 base_scale;
            u8 read_scale;

            base_scale = (u16)creature->turn_speed;
            /* BYTES: loads 32-bit word at 0x84 and shifts right 24 rather than byte load at 0x87. */
            read_scale = (u32)(*(s32 *)&creature->accuracy) >> 24;
            creature->turn_speed = base_scale * 2;
            read_scale *= 2;
            creature->speed_scale = read_scale;
        }
    }

    {

        effect_or_stat = get_entity_effect_value(creature, STATUS_SPEED);
        if (effect_or_stat > 0) {
            creature->turn_speed = (u16)creature->turn_speed * 2;
            creature->speed_scale = creature->speed_scale * 2;
        } else if (effect_or_stat < 0) {
            creature->turn_speed >>= 1;
            creature->speed_scale = creature->speed_scale >> 1;
        }
    }

    if (creature->talent_flags & TALENT_HP_INCREASED) {
        effect_or_stat = creature->level_max_hp * 2;
        if (effect_or_stat >= 0x100) {
            effect_or_stat = 0xFF;
        }
        creature->max_hp = effect_or_stat;
    } else {
        creature->max_hp = creature->level_max_hp;
    }

    if (creature->talent_flags & TALENT_MP_INCREASED) {
        effect_or_stat = creature->level_max_mp * 2;
        if (effect_or_stat >= 0x100) {
            effect_or_stat = 0xFF;
        }
        creature->max_mp = effect_or_stat;
    } else {
        creature->max_mp = creature->level_max_mp;
    }

    if (creature->talent_flags & TALENT_STRENGTH_INCREASED) {
        effect_or_stat = creature->attack * 2;
        if (effect_or_stat >= 0x100) {
            effect_or_stat = 0xFF;
        }
        creature->base_attack = effect_or_stat;
    } else {
        creature->base_attack = creature->attack;
    }

    if (creature->talent_flags & TALENT_HARD) {
        effect_or_stat = creature->defense * 2;
        if (effect_or_stat >= 0x100) {
            effect_or_stat = 0xFF;
        }
        creature->base_defense = effect_or_stat;
    } else {
        creature->base_defense = creature->defense;
    }

    {
        s32 slot_index;

        for (slot_index = 2; slot_index >= 0; slot_index--) {
            if (creature->abilities[slot_index].id != 0) {
                if (creature->talent_flags & TALENT_MAGIC_ATTACK_INCREASED) {
                    effect_or_stat = creature->abilities[slot_index].stored_level * 2;
                    if (effect_or_stat >= 0x64) {
                        effect_or_stat = 0x63;
                    }
                    creature->abilities[slot_index].effective_level = effect_or_stat;
                } else {
                    creature->abilities[slot_index].effective_level = creature->abilities[slot_index].stored_level;
                }
            }
        }
    }

    if (creature->talent_flags & TALENT_CONFUSION_PROOF) {
        creature->property_flags |= ACTOR_RESIST_CONFUSION;
        creature->state_flags &= ~ACTOR_CONFUSED;
    }

    if (creature->talent_flags & TALENT_SLEEP_PROOF) {
        creature->property_flags |= ACTOR_RESIST_SLEEP;
        creature->state_flags &= ~ACTOR_ASLEEP;
    } else {
        creature->property_flags &= ~ACTOR_RESIST_SLEEP;
    }

    if (creature->talent_flags & TALENT_BLIND_PROOF) {
        creature->property_flags |= ACTOR_RESIST_BLIND;
        creature->state_flags &= ~ACTOR_BLIND;
    } else {
        creature->property_flags &= ~ACTOR_RESIST_BLIND;
    }

    if (creature->talent_flags & TALENT_PARALYSIS_PROOF) {
        creature->property_flags |= ACTOR_RESIST_PARALYSIS;
        creature->state_flags &= ~ACTOR_PARALYZED;
    } else {
        creature->property_flags &= ~ACTOR_RESIST_PARALYSIS;
    }

    if (creature->talent_flags & TALENT_POISON_PROOF) {
        creature->property_flags |= ACTOR_RESIST_POISON;
        creature->state_flags &= ~ACTOR_POISONED;
    } else {
        creature->property_flags &= ~ACTOR_RESIST_POISON;
    }

    if (creature->talent_flags & TALENT_SPELL_PROOF) {
        creature->property_flags |= ACTOR_RESIST_MAGIC_BIND;
        creature->state_flags &= ~ACTOR_MAGIC_BOUND;
    } else {
        creature->property_flags &= ~ACTOR_RESIST_MAGIC_BIND;
    }

    if (creature->talent_flags & TALENT_ATROCIOUS) {
        creature->state_flags |= ACTOR_ANGRY;
        creature->property_flags &= ~0x1000;
    }

    appearance_talents = creature->talent_flags;
    if ((appearance_talents & TALENT_KEEPS_APPEARANCE) && (creature->species >= MONSTER_DRAGON && creature->species <= MONSTER_MAXIMUM) &&
        (creature->carried_item.subtype != ITEM_LEVA_FRUIT)) {
        creature->talent_flags = appearance_talents & ~TALENT_KEEPS_APPEARANCE;
    }
}
