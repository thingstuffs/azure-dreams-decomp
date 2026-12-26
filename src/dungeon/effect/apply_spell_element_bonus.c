#include "shared/item_ids.h"
#include "dungeon/actor/spell_resource_ids_data.h"
#include "shared/actor_property_flags.h"
#include "common.h"
#include "shared/entity.h"
#include "dungeon/effect.h"
#include "dungeon/player.h"

#include "dungeon/actor.h"
#include "shared/spell_ids.h"

/* Apply effect flags and value bonuses based on the effect and attached record data. */
void apply_spell_element_bonus(s16 effect_id, ActorRecord *unused_target, ActorRecord *actor) {
    s32 bonus_base;
    s32 updated_flags;
    DungeonItemEntry *fire_weapon;
    DungeonItemEntry *water_weapon;
    DungeonItemEntry *wind_weapon;

    switch ((s16)get_weapon_spell_id(effect_id)) {
    case SPELL_BREATH:
    {
        s32 value_bonus =
            actor->attack_power * current_spell_effect_variant / (current_spell_effect_variant
            + 1);
        actor->flags14 |=
            ACTOR_ELEMENT_FIRE;
        actor->attack_power += value_bonus;
        return;
    }
    case SPELL_NEABREATH:
    {
        s32 value_bonus =
            actor->attack_power * current_spell_effect_variant / (current_spell_effect_variant
            + 1);
        actor->flags14 |=
            ACTOR_ELEMENT_WATER;
        actor->attack_power += value_bonus;
        return;
    }
    case SPELL_NOABREATH:
    {
        s32 value_bonus =
            actor->attack_power * current_spell_effect_variant / (current_spell_effect_variant
            + 1);
        actor->flags14 |=
            ACTOR_ELEMENT_WIND;
        actor->attack_power += value_bonus;
        return;
    }
    case SPELL_BRID:
        fire_weapon = actor->weapon;
        actor->flags14 |= ACTOR_ELEMENT_FIRE;
        if (fire_weapon->kind == ITEM_KIND_WAND) {
            if (fire_weapon->subtype == (ITEM_SCARLET_WAND)) {
                actor->attack_power += actor->attack_power * current_spell_effect_variant * 2 /
                    (current_spell_effect_variant + 1);
                return;
            }
            actor->attack_power += actor->attack_power * (current_spell_effect_variant
                + (current_spell_effect_variant >> 1)) / (current_spell_effect_variant + 1);
            return;
        }
        bonus_base = actor->attack_power - ((get_clamped_adjusted_value(actor) << 0x10) >> 0xF);
        if (bonus_base < 0) {
            bonus_base = 0;
        }
        if (actor->weapon->subtype == ITEM_FIRE_SWORD) {
            actor->attack_power += (bonus_base * (current_spell_effect_variant
                + (current_spell_effect_variant >> 1))) / (current_spell_effect_variant
                + 1);
        } else {
            actor->attack_power +=
                (bonus_base * current_spell_effect_variant) / (current_spell_effect_variant + 1);
        }
        return;
    case SPELL_NEABRID:
        water_weapon = actor->weapon;
        actor->flags14 |= ACTOR_ELEMENT_WATER;
        if (water_weapon->kind == ITEM_KIND_WAND) {
            if (water_weapon->subtype == (ITEM_STREAM_WAND)) {
                actor->attack_power += actor->attack_power * current_spell_effect_variant * 2 /
                    (current_spell_effect_variant + 1);
                return;
            }
            actor->attack_power += actor->attack_power * (current_spell_effect_variant
                + (current_spell_effect_variant >> 1)) / (current_spell_effect_variant + 1);
            return;
        }
        bonus_base = actor->attack_power - ((get_clamped_adjusted_value(actor) << 0x10) >> 0xF);
        if (bonus_base < 0) {
            bonus_base = 0;
        }
        if (actor->weapon->subtype == ITEM_BLIZZARD_SWORD) {
            actor->attack_power += (bonus_base * (current_spell_effect_variant
                + (current_spell_effect_variant >> 1))) / (current_spell_effect_variant
                + 1);
        } else {
            actor->attack_power +=
                (bonus_base * current_spell_effect_variant) / (current_spell_effect_variant + 1);
        }
        return;
    case SPELL_NOABRID:
        wind_weapon = actor->weapon;
        actor->flags14 |= ACTOR_ELEMENT_WIND;
        if (wind_weapon->kind == ITEM_KIND_WAND) {
            if (wind_weapon->subtype == (ITEM_GULF_WAND)) {
                actor->attack_power += actor->attack_power * current_spell_effect_variant * 2 /
                    (current_spell_effect_variant + 1);
                return;
            }
            actor->attack_power += actor->attack_power * (current_spell_effect_variant
                + (current_spell_effect_variant >> 1)) / (current_spell_effect_variant + 1);
            return;
        }
        bonus_base = actor->attack_power - ((get_clamped_adjusted_value(actor) << 0x10) >> 0xF);
        if (bonus_base < 0) {
            bonus_base = 0;
        }
        if (actor->weapon->subtype == ITEM_GULFWIND_SWORD) {
            actor->attack_power += (bonus_base * (current_spell_effect_variant
                + (current_spell_effect_variant >> 1))) / (current_spell_effect_variant
                + 1);
        } else {
            actor->attack_power +=
                (bonus_base * current_spell_effect_variant) / (current_spell_effect_variant + 1);
        }
        return;
    case SPELL_POISON:
    case SPELL_LADOWN:
    case SPELL_LAGRAVE:
        actor->flags14 |= ACTOR_ELEMENT_FIRE;
        return;
    case SPELL_NEAPOISON:
    case SPELL_LEDOWN:
    case SPELL_LEOGRAVE:
        actor->flags14 |= ACTOR_ELEMENT_WATER;
        return;
    case SPELL_DEAWALL:
    case SPELL_DEAMIRROR:
        actor->flags14 |= ACTOR_ELEMENT_FIRE;
        return;
    case SPELL_DEWALL:
    case SPELL_DEMIRROR:
        actor->flags14 |= ACTOR_ELEMENT_WATER;
        return;
    case SPELL_DEAROCK:
        actor->flags14 |= ACTOR_ELEMENT_FIRE;
        return;
    case SPELL_DEROCK:
        actor->flags14 |= ACTOR_ELEMENT_WATER;
        return;
    case SPELL_LABLIND:
    case SPELL_LABIND:
    case SPELL_LASLEEP:
        actor->flags14 |= ACTOR_ELEMENT_FIRE;
        return;
    case SPELL_LEBLIND:
    case SPELL_LEBIND:
    case SPELL_LESLEEP:
        actor->flags14 |= ACTOR_ELEMENT_WATER;
        return;
    case SPELL_NOAPOISON:
    case SPELL_DEOWALL:
    case SPELL_DEOMIRROR:
    case SPELL_DEOROCK:
    case SPELL_LOBLIND:
    case SPELL_LOBIND:
    case SPELL_LOSLEEP:
    case SPELL_LODOWN:
    case SPELL_LOGRAVE:
        updated_flags = actor->flags14 | ACTOR_ELEMENT_WIND;
        actor->flags14 = updated_flags;
        return;
    case SPELL_ACID_RAIN:
    default:
        return;
    }
}
