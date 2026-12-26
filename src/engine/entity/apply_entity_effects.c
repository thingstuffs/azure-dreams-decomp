#include "shared/item_ids.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_status_ids.h"
#include "common.h"
#include "engine/entity.h"
#include "shared/monster_ids.h"


/* Apply entity effects to scale, stats, and status flags. */
void apply_entity_effects(ActorRecord *actor)
{
    s32 effect_flags;
    s32 boosted_stat;

    {
        s32 scale_flags;

        actor->turn_speed = 0x100;
        scale_flags = actor->status_flags;
        actor->unk_87 = 0x10;
        if (scale_flags & TALENT_QUICK) {
            s32 base_scale;
            u8 read_scale;

            base_scale = (u16)actor->turn_speed;
            /* BYTES: loads 32-bit word at 0x84 and shifts right 24 rather than byte load at 0x87. */
            read_scale = (u32)(*(s32 *)&actor->accuracy) >> 24;
            actor->turn_speed = base_scale * 2;
            read_scale *= 2;
            actor->unk_87 = read_scale;
        }
    }

    {

        boosted_stat = get_entity_effect_value(actor, STATUS_SPEED);
        if (boosted_stat > 0) {
            actor->turn_speed = (u16)actor->turn_speed * 2;
            actor->unk_87 = actor->unk_87 * 2;
        } else if (boosted_stat < 0) {
            actor->turn_speed >>= 1;
            actor->unk_87 = actor->unk_87 >> 1;
        }
    }

    if (actor->status_flags & TALENT_HP_INCREASED) {
        boosted_stat = actor->level_max_hp * 2;
        if (boosted_stat >= 0x100) {
            boosted_stat = 0xFF;
        }
        actor->max_hp = boosted_stat;
    } else {
        actor->max_hp = actor->level_max_hp;
    }

    if (actor->status_flags & TALENT_MP_INCREASED) {
        boosted_stat = actor->level_max_mp * 2;
        if (boosted_stat >= 0x100) {
            boosted_stat = 0xFF;
        }
        actor->max_mp = boosted_stat;
    } else {
        actor->max_mp = actor->level_max_mp;
    }

    if (actor->status_flags & TALENT_STRENGTH_INCREASED) {
        boosted_stat = actor->attack * 2;
        if (boosted_stat >= 0x100) {
            boosted_stat = 0xFF;
        }
        actor->base_attack = boosted_stat;
    } else {
        actor->base_attack = actor->attack;
    }

    if (actor->status_flags & TALENT_HARD) {
        boosted_stat = actor->defense * 2;
        if (boosted_stat >= 0x100) {
            boosted_stat = 0xFF;
        }
        actor->base_defense = boosted_stat;
    } else {
        actor->base_defense = actor->defense;
    }

    {
        s32 slot_index;

        for (slot_index = 2; slot_index >= 0; slot_index--) {
            if (actor->abilities[slot_index].id != 0) {
                if (actor->status_flags & TALENT_MAGIC_ATTACK_INCREASED) {
                    boosted_stat = actor->abilities[slot_index].stored_level * 2;
                    if (boosted_stat >= 0x64) {
                        boosted_stat = 0x63;
                    }
                    actor->abilities[slot_index].effective_level = boosted_stat;
                } else {
                    actor->abilities[slot_index].effective_level = actor->abilities[slot_index].stored_level;
                }
            }
        }
    }

    if (actor->status_flags & TALENT_CONFUSION_PROOF) {
        actor->flags14 |= ACTOR_RESIST_CONFUSION;
        actor->flags1C &= ~ACTOR_CONFUSED;
    }

    if (actor->status_flags & TALENT_SLEEP_PROOF) {
        actor->flags14 |= ACTOR_RESIST_SLEEP;
        actor->flags1C &= ~ACTOR_ASLEEP;
    } else {
        actor->flags14 &= ~ACTOR_RESIST_SLEEP;
    }

    if (actor->status_flags & TALENT_BLIND_PROOF) {
        actor->flags14 |= ACTOR_RESIST_BLIND;
        actor->flags1C &= ~ACTOR_BLIND;
    } else {
        actor->flags14 &= ~ACTOR_RESIST_BLIND;
    }

    if (actor->status_flags & TALENT_PARALYSIS_PROOF) {
        actor->flags14 |= ACTOR_RESIST_PARALYSIS;
        actor->flags1C &= ~ACTOR_PARALYZED;
    } else {
        actor->flags14 &= ~ACTOR_RESIST_PARALYSIS;
    }

    if (actor->status_flags & TALENT_POISON_PROOF) {
        actor->flags14 |= ACTOR_RESIST_POISON;
        actor->flags1C &= ~ACTOR_POISONED;
    } else {
        actor->flags14 &= ~ACTOR_RESIST_POISON;
    }

    if (actor->status_flags & TALENT_SPELL_PROOF) {
        actor->flags14 |= ACTOR_RESIST_MAGIC_BIND;
        actor->flags1C &= ~ACTOR_MAGIC_BOUND;
    } else {
        actor->flags14 &= ~ACTOR_RESIST_MAGIC_BIND;
    }

    if (actor->status_flags & TALENT_ATROCIOUS) {
        actor->flags1C |= ACTOR_ANGRY;
        actor->flags14 &= ~0x1000;
    }

    effect_flags = actor->status_flags;
    if ((effect_flags & TALENT_KEEPS_APPEARANCE) && (actor->species >= MONSTER_DRAGON && actor->species <= MONSTER_MAXIMUM) &&
        (actor->carried_item.subtype != ITEM_LEVA_FRUIT)) {
        actor->status_flags = effect_flags & ~TALENT_KEEPS_APPEARANCE;
    }
}
