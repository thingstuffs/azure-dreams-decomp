#include "shared/item_ids.h"
#include "dungeon/actor/spell_resource_ids_data.h"
#include "shared/actor_property_flags.h"
#include "common.h"
#include "shared/entity.h"
#include "dungeon/effect.h"
#include "dungeon/player.h"

#include "dungeon/actor.h"
#include "shared/spell_ids.h"

/* Apply the spell's element to the attack. Breath and Brid variants also boost attack power, with weapon bonuses
 * for Brid. */
void apply_spell_element_bonus(s16 spell_id, ActorRecord *unused_target, ActorRecord *actor) {
    s32 bonus_base;
    s32 updated_flags;
    DungeonItemEntry *brid_weapon;
    DungeonItemEntry *neabrid_weapon;
    DungeonItemEntry *noabrid_weapon;

    switch ((s16)get_weapon_spell_id(spell_id)) {
    case SPELL_BREATH: {
        s32 attack_bonus =
            actor->creature.attack_power * current_spell_effect_variant / (current_spell_effect_variant + 1);
        actor->creature.property_flags |=
            ACTOR_ELEMENT_FIRE;
        actor->creature.attack_power += attack_bonus;
        return;
    }
    case SPELL_NEABREATH: {
        s32 attack_bonus =
            actor->creature.attack_power * current_spell_effect_variant / (current_spell_effect_variant + 1);
        actor->creature.property_flags |=
            ACTOR_ELEMENT_WATER;
        actor->creature.attack_power += attack_bonus;
        return;
    }
    case SPELL_NOABREATH: {
        s32 attack_bonus =
            actor->creature.attack_power * current_spell_effect_variant / (current_spell_effect_variant + 1);
        actor->creature.property_flags |=
            ACTOR_ELEMENT_WIND;
        actor->creature.attack_power += attack_bonus;
        return;
    }
    case SPELL_BRID:
        brid_weapon = actor->creature.weapon;
        actor->creature.property_flags |= ACTOR_ELEMENT_FIRE;
        if (brid_weapon->kind == ITEM_KIND_WAND) {
            if (brid_weapon->subtype == (ITEM_SCARLET_WAND)) {
                actor->creature.attack_power += actor->creature.attack_power * current_spell_effect_variant * 2 /
                                                (current_spell_effect_variant + 1);
                return;
            }
            actor->creature.attack_power += actor->creature.attack_power *
                                            (current_spell_effect_variant + (current_spell_effect_variant >> 1)) /
                                            (current_spell_effect_variant + 1);
            return;
        }
        bonus_base = actor->creature.attack_power - ((get_clamped_attack_bonus(actor) << 16) >> 15);
        if (bonus_base < 0) {
            bonus_base = 0;
        }
        if (actor->creature.weapon->subtype == ITEM_FIRE_SWORD) {
            actor->creature.attack_power +=
                (bonus_base * (current_spell_effect_variant + (current_spell_effect_variant >> 1))) /
                (current_spell_effect_variant + 1);
        } else {
            actor->creature.attack_power +=
                (bonus_base * current_spell_effect_variant) / (current_spell_effect_variant + 1);
        }
        return;
    case SPELL_NEABRID:
        neabrid_weapon = actor->creature.weapon;
        actor->creature.property_flags |= ACTOR_ELEMENT_WATER;
        if (neabrid_weapon->kind == ITEM_KIND_WAND) {
            if (neabrid_weapon->subtype == (ITEM_STREAM_WAND)) {
                actor->creature.attack_power += actor->creature.attack_power * current_spell_effect_variant * 2 /
                                                (current_spell_effect_variant + 1);
                return;
            }
            actor->creature.attack_power += actor->creature.attack_power *
                                            (current_spell_effect_variant + (current_spell_effect_variant >> 1)) /
                                            (current_spell_effect_variant + 1);
            return;
        }
        bonus_base = actor->creature.attack_power - ((get_clamped_attack_bonus(actor) << 16) >> 15);
        if (bonus_base < 0) {
            bonus_base = 0;
        }
        if (actor->creature.weapon->subtype == ITEM_BLIZZARD_SWORD) {
            actor->creature.attack_power +=
                (bonus_base * (current_spell_effect_variant + (current_spell_effect_variant >> 1))) /
                (current_spell_effect_variant + 1);
        } else {
            actor->creature.attack_power +=
                (bonus_base * current_spell_effect_variant) / (current_spell_effect_variant + 1);
        }
        return;
    case SPELL_NOABRID:
        noabrid_weapon = actor->creature.weapon;
        actor->creature.property_flags |= ACTOR_ELEMENT_WIND;
        if (noabrid_weapon->kind == ITEM_KIND_WAND) {
            if (noabrid_weapon->subtype == (ITEM_GULF_WAND)) {
                actor->creature.attack_power += actor->creature.attack_power * current_spell_effect_variant * 2 /
                                                (current_spell_effect_variant + 1);
                return;
            }
            actor->creature.attack_power += actor->creature.attack_power *
                                            (current_spell_effect_variant + (current_spell_effect_variant >> 1)) /
                                            (current_spell_effect_variant + 1);
            return;
        }
        bonus_base = actor->creature.attack_power - ((get_clamped_attack_bonus(actor) << 16) >> 15);
        if (bonus_base < 0) {
            bonus_base = 0;
        }
        if (actor->creature.weapon->subtype == ITEM_GULFWIND_SWORD) {
            actor->creature.attack_power +=
                (bonus_base * (current_spell_effect_variant + (current_spell_effect_variant >> 1))) /
                (current_spell_effect_variant + 1);
        } else {
            actor->creature.attack_power +=
                (bonus_base * current_spell_effect_variant) / (current_spell_effect_variant + 1);
        }
        return;
    case SPELL_POISON:
    case SPELL_LADOWN:
    case SPELL_LAGRAVE:
        actor->creature.property_flags |= ACTOR_ELEMENT_FIRE;
        return;
    case SPELL_NEAPOISON:
    case SPELL_LEDOWN:
    case SPELL_LEOGRAVE:
        actor->creature.property_flags |= ACTOR_ELEMENT_WATER;
        return;
    case SPELL_DEAWALL:
    case SPELL_DEAMIRROR:
        actor->creature.property_flags |= ACTOR_ELEMENT_FIRE;
        return;
    case SPELL_DEWALL:
    case SPELL_DEMIRROR:
        actor->creature.property_flags |= ACTOR_ELEMENT_WATER;
        return;
    case SPELL_DEAROCK:
        actor->creature.property_flags |= ACTOR_ELEMENT_FIRE;
        return;
    case SPELL_DEROCK:
        actor->creature.property_flags |= ACTOR_ELEMENT_WATER;
        return;
    case SPELL_LABLIND:
    case SPELL_LABIND:
    case SPELL_LASLEEP:
        actor->creature.property_flags |= ACTOR_ELEMENT_FIRE;
        return;
    case SPELL_LEBLIND:
    case SPELL_LEBIND:
    case SPELL_LESLEEP:
        actor->creature.property_flags |= ACTOR_ELEMENT_WATER;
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
        updated_flags = actor->creature.property_flags | ACTOR_ELEMENT_WIND;
        actor->creature.property_flags = updated_flags;
        return;
    case SPELL_ACID_RAIN:
    default:
        return;
    }
}
