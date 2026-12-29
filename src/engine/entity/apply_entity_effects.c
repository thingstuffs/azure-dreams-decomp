#include "shared/item_ids.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "engine/entity.h"
#include "shared/monster_ids.h"
#include "shared/spell_ids.h"


/* These bounds cap boosted_stat before it becomes an ability level. */
enum BoostedAbilityLimit {
    BOOSTED_ABILITY_MAX = 0x63, /* Store this maximum effective level after the magic talent doubles the level */
    BOOSTED_ABILITY_LIMIT = 0x64, /* Clamp doubled ability levels at or above this threshold */
};

/* FamiliarRecord.turn_speed starts at this rate before modifiers. */
enum ActorTurnSpeed {
    TURN_SPEED_NORMAL = 0x100, /* Start at normal speed before applying the quick talent and speed status */
};

/* Recalculates an actor's turn speed, HP and MP limits, base attack and defense, ability levels and resistances from
 * effects and talents. */
void apply_entity_effects(FamiliarRecord *creature)
{
    s32 appearance_talents;
    s32 speed_effect_or_stat;

    {
        s32 talent_flags;

        creature->turn_speed = TURN_SPEED_NORMAL;
        talent_flags = creature->talent_flags;
        creature->speed_scale = ACTOR_SPEED_SCALE_NORMAL;
        if (talent_flags & TALENT_QUICK) {
            s32 base_turn_speed;
            u8 speed_scale;

            base_turn_speed = (u16)creature->turn_speed;
            /* BYTES: loads 32-bit word at 0x84 and shifts right 24 rather than byte load at 0x87. */
            speed_scale = (u32)(*(s32 *)&creature->accuracy) >> 24;
            creature->turn_speed = base_turn_speed * 2;
            speed_scale *= 2;
            creature->speed_scale = speed_scale;
        }
    }

    {

        speed_effect_or_stat = get_entity_effect_value(creature, STATUS_SPEED);
        if (speed_effect_or_stat > 0) {
            creature->turn_speed = (u16)creature->turn_speed * 2;
            creature->speed_scale = creature->speed_scale * 2;
        } else if (speed_effect_or_stat < 0) {
            creature->turn_speed >>= 1;
            creature->speed_scale = creature->speed_scale >> 1;
        }
    }

    if (creature->talent_flags & TALENT_HP_INCREASED) {
        speed_effect_or_stat = creature->level_max_hp * 2;
        if (speed_effect_or_stat >= ACTOR_STAT_LIMIT) {
            speed_effect_or_stat = ACTOR_STAT_MAX;
        }
        creature->max_hp = speed_effect_or_stat;
    } else {
        creature->max_hp = creature->level_max_hp;
    }

    if (creature->talent_flags & TALENT_MP_INCREASED) {
        speed_effect_or_stat = creature->level_max_mp * 2;
        if (speed_effect_or_stat >= ACTOR_STAT_LIMIT) {
            speed_effect_or_stat = ACTOR_STAT_MAX;
        }
        creature->max_mp = speed_effect_or_stat;
    } else {
        creature->max_mp = creature->level_max_mp;
    }

    if (creature->talent_flags & TALENT_STRENGTH_INCREASED) {
        speed_effect_or_stat = creature->attack * 2;
        if (speed_effect_or_stat >= ACTOR_STAT_LIMIT) {
            speed_effect_or_stat = ACTOR_STAT_MAX;
        }
        creature->base_attack = speed_effect_or_stat;
    } else {
        creature->base_attack = creature->attack;
    }

    if (creature->talent_flags & TALENT_HARD) {
        speed_effect_or_stat = creature->defense * 2;
        if (speed_effect_or_stat >= ACTOR_STAT_LIMIT) {
            speed_effect_or_stat = ACTOR_STAT_MAX;
        }
        creature->base_defense = speed_effect_or_stat;
    } else {
        creature->base_defense = creature->defense;
    }

    {
        s32 slot_index;

        for (slot_index = ACTOR_LAST_ABILITY_SLOT; slot_index >= 0; slot_index--) {
            if (creature->abilities[slot_index].id != SPELL_NONE) {
                if (creature->talent_flags & TALENT_MAGIC_ATTACK_INCREASED) {
                    speed_effect_or_stat = creature->abilities[slot_index].stored_level * 2;
                    if (speed_effect_or_stat >= BOOSTED_ABILITY_LIMIT) {
                        speed_effect_or_stat = BOOSTED_ABILITY_MAX;
                    }
                    creature->abilities[slot_index].effective_level = speed_effect_or_stat;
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
