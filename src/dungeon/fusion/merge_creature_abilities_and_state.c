#include "dungeon/player/familiar_record.h"
#include "dungeon/player.h"
#include "dungeon/level/unlink_entity_node_api.h"
#include "shared/game_state.h"
#include "shared/monster_ids.h"
#include "shared/spell_ids.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_flags.h"

#include "common.h"
#include "shared/dungeon_item_entries.h"
#include "shared/def_table.h"
#include "shared/record_ptrs.h"
#include "shared/object_flags.h"
#include "shared/dungeon_moving_views.h"
#include "engine/entity.h"
#include "dungeon/player/state.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/actor/state.h"
#include "dungeon/actor/object.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "slus.h"
#include "dungeon/item.h"
struct Entity;

#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"

#include "shared/dungeon_floor.h"
#include "shared/object_node.h"
#include "dungeon/level/map_cell_flags.h"
#include "dungeon/actor.h"
#include "shared/item_ids.h"

enum { MERGE_SOURCE_COUNT = 2 };
enum { MERGE_CANDIDATE_COUNT = 6 };

/* Which of one creature's three ability slots the merge has already taken. */
typedef struct AbilitySeenRow {
    u8 seen[ACTOR_ABILITY_COUNT];
} AbilitySeenRow;

enum FusionSide { RESULT_SIDE, DONOR_SIDE };
enum DonorHutAction { HUT_UNCHANGED, TRANSFER_DONOR_SLOT, CLEAR_DONOR_SLOT };

static __inline__ ActorRecord *source_actor(s32 side, ActorRecord *result, ActorRecord *donor)
{
    return side == RESULT_SIDE ? result : donor;
}

static __inline__ ActorRecord *other_actor(s32 side, ActorRecord *result, ActorRecord *donor)
{
    return side != RESULT_SIDE ? result : donor;
}

enum SpellForm { FIRE_FORM = 1, WATER_FORM, WIND_FORM };

static __inline__ s32 spell_variant(s32 id, enum SpellForm form)
{
    return (id - 1) / 3 * 3 + form;
}

/* Fusion starts with a reduced ability_limit. */
enum FusionAbilityLimit {
    FUSION_DEFAULT_ABILITY_LIMIT = 2, /* Keep at most two spells unless one parent already uses the final slot */
};

/* Fuse two familiars. A destination receives a preview. With no destination,
 * change the chosen familiar in place and remove the donor. Return zero if
 * the two familiars cannot fuse. */
ActorRecord *merge_creature_abilities_and_state(ActorRecord *first, ActorRecord *second,
                                                ActorRecord *destination)
{
    AbilitySeenRow used[MERGE_SOURCE_COUNT];
    ActorAbility merged[ACTOR_ABILITY_COUNT];
    u16 merged_element;
    u16 ability_limit;
    s32 match_slot;
    s16 next_slot;
    enum DonorHutAction hut_action;
    s32 i;
    ActorRecord *result;
    ActorRecord *donor;

    ability_limit = FUSION_DEFAULT_ABILITY_LIMIT;
    result = choose_fusion_form_and_element(first, second, &merged_element);
    if (result == 0) {
        return 0;
    }

    /* Substitute the preview copy before picking the other participant as donor. */
    if (destination != 0) {
        copy_entity_record(destination, &result->creature);
        if (first == result) {
            result = first = destination;
        } else {
            result = second = destination;
        }
    }
    donor = first == result ? second : first;

    /* Replace just the element bits of the chosen body. */
    result->creature.property_flags &= ~ACTOR_ELEMENT_MASK;
    result->creature.property_flags |= merged_element;

    /* Clear all three slots because even empty slots will be written back. */
    /* BYTES: An index of its own for this loop compiles to other code. */
    for (next_slot = ACTOR_LAST_ABILITY_SLOT; next_slot >= 0; next_slot--) {
        merged[next_slot].id = SPELL_NONE;
        merged[next_slot].stored_level = 0;
        used[RESULT_SIDE].seen[next_slot] = used[DONOR_SIDE].seen[next_slot] = 0;
    }

    /* Start with the result's first eligible species spell group, then the donor's.
     * Within a group the higher stored level wins. Ties favor the familiar
     * whose slot we started from. */
    next_slot = 0;
    {
        s16 result_primary = find_actor_slot_by_initial_ability_group(result);

        if (result_primary >= 0) {
            used[RESULT_SIDE].seen[result_primary] = 1;
            match_slot = find_ability_slot_by_group(donor, result->creature.abilities[result_primary].id);
            if (match_slot >= 0) {
                used[DONOR_SIDE].seen[match_slot] = 1;
            }
            if (match_slot >= 0
                && result->creature.abilities[result_primary].stored_level
                    < donor->creature.abilities[match_slot].stored_level) {
                merged[next_slot].id = donor->creature.abilities[match_slot].id;
                merged[next_slot].stored_level = donor->creature.abilities[match_slot].stored_level;
            } else {
                merged[next_slot].id = result->creature.abilities[result_primary].id;
                merged[next_slot].stored_level = result->creature.abilities[result_primary].stored_level;
            }
            next_slot += 1;
        }
    }

    /* Skip the donor's initial group if the first choice already used it. */
    {
        s16 donor_primary = find_actor_slot_by_initial_ability_group(donor);

        if (donor_primary >= 0 && used[DONOR_SIDE].seen[donor_primary] == 0) {
            match_slot = find_ability_slot_by_group(result, donor->creature.abilities[donor_primary].id);
            if (match_slot >= 0) {
                used[RESULT_SIDE].seen[match_slot] = 1;
            }
            used[DONOR_SIDE].seen[donor_primary] = 1;
            if (match_slot >= 0
                && donor->creature.abilities[donor_primary].stored_level
                    < result->creature.abilities[match_slot].stored_level) {
                merged[next_slot].id = result->creature.abilities[match_slot].id;
                merged[next_slot].stored_level = result->creature.abilities[match_slot].stored_level;
            } else {
                merged[next_slot].id = donor->creature.abilities[donor_primary].id;
                merged[next_slot].stored_level = donor->creature.abilities[donor_primary].stored_level;
            }
            next_slot += 1;
        }
    }

    /* Keep the two-slot limit unless either third slot is occupied. */
    if (result->creature.abilities[ACTOR_LAST_ABILITY_SLOT].id != SPELL_NONE ||
        donor->creature.abilities[ACTOR_LAST_ABILITY_SLOT].id != SPELL_NONE) {
        ability_limit = ACTOR_ABILITY_COUNT;
    }

    /* Fill the remaining slots. For each slot, visit the result before the donor. */
    {
        s16 side;
        AbilitySeenRow *seen_rows;

        side = RESULT_SIDE;
        i = 0;
        seen_rows = used;
        for (; i < MERGE_CANDIDATE_COUNT; i++) {
            ActorRecord *source;
            s32 slot;

            if (next_slot >= ability_limit) {
                break;
            }
            source = source_actor(side, result, donor);
            slot = i >> 1; /* BYTES: With slot in place of each i >> 1 below the code differs. */
            if (source->creature.abilities[slot].id != SPELL_NONE
                && seen_rows[side].seen[slot] == 0) {
                ActorRecord *other;
                ActorAbility *merged_entry;

                /* BYTES: Each use from here on selects its familiar again. With source and other the code differs. */
                other = other_actor(side, result, donor);
                match_slot = find_ability_slot_by_group(other,
                    source_actor(side, result, donor)->creature.abilities[slot].id);
                if (match_slot >= 0) {
                    u8 *other_seen = side == RESULT_SIDE
                        ? used[DONOR_SIDE].seen : seen_rows[RESULT_SIDE].seen;

                    other_seen[match_slot] = 1;
                }
                if (match_slot >= 0 && source_actor(side, result, donor)->creature.abilities[i >> 1].stored_level
                        < other_actor(side, result, donor)->creature.abilities[match_slot].stored_level) {
                    ActorAbility *out = &merged[next_slot];

                    out->id = other_actor(side, result, donor)->creature.abilities[match_slot].id;
                    out->stored_level =
                        other_actor(side, result, donor)->creature.abilities[match_slot].stored_level;
                } else {
                    ActorAbility *out = &merged[next_slot];

                    out->id = source_actor(side, result, donor)->creature.abilities[i >> 1].id;
                    out->stored_level =
                        source_actor(side, result, donor)->creature.abilities[i >> 1].stored_level;
                }
                merged_entry = &merged[next_slot];

                /* Only the first Dark Wave ID is cleared. Its slot still counts. */
                if (merged_entry->id == SPELL_DARK_WAVE) {
                    merged_entry->id = SPELL_NONE;
                    merged_entry->stored_level = 0;
                }
                next_slot += 1;
                seen_rows[side].seen[i >> 1] = 1;
            }
            side ^= 1;
        }
    }

    /* Use the species default only if neither pass selected a spell. */
    if (next_slot == 0) {
        merged[0].id = species_default_ability[result->creature.species];
        merged[0].stored_level = 1;
    }

    /* Change mismatched spells within their group. The three consecutive
     * IDs are the fire, water and wind forms, in that order. */
    for (i = ACTOR_LAST_ABILITY_SLOT; i >= 0; i--) {
        if (merged[i].id != SPELL_NONE) {
            if (!(spell_definitions[merged[i].id].element_flags
                  & ACTOR_ELEMENT_MASK & result->creature.property_flags)) {
                if (result->creature.property_flags & ACTOR_ELEMENT_FIRE) {
                    merged[i].id = spell_variant(merged[i].id, FIRE_FORM);
                } else if (result->creature.property_flags & ACTOR_ELEMENT_WATER) {
                    merged[i].id = spell_variant(merged[i].id, WATER_FORM);
                } else if (result->creature.property_flags & ACTOR_ELEMENT_WIND) {
                    merged[i].id = spell_variant(merged[i].id, WIND_FORM);
                }
            }
        }
        result->creature.abilities[i].id = merged[i].id;
        result->creature.abilities[i].stored_level = merged[i].stored_level;
    }

    /* Combine native talents before recalculating spell levels and max MP.
     * BUG: For either frogged familiar the mask comes from the frog species
     * (0x2E), which has no native talents. Fusion loses that familiar's talents.
     * Use the saved original species to select the mask.
     */
    {
        s32 donor_talents = monster_native_trait_masks[donor->creature.species] & donor->creature.talent_flags;

        result->creature.talent_flags =
            (result->creature.talent_flags & monster_native_trait_masks[result->creature.species]) | donor_talents;
    }
    apply_entity_effects(&result->creature);

    /*
     * BUG: the MP sum is truncated to 16 bits before halving. A sum of 256 MP or more loses 128 MP from
     * the average. The sum should be halved before narrowing.
     */
    /* BYTES: Using the two bytes separately changes the code for the same 8.8 MP calculation. */
    *(u16 *)&result->creature.mp_fraction =
        (u16)(*(u16 *)&result->creature.mp_fraction + *(u16 *)&donor->creature.mp_fraction) >> 1;
    if (result->creature.max_mp < result->creature.mp) {
        result->creature.mp = result->creature.max_mp;
    }
    result->creature.mp_fraction = MP_FRACTION_MAX;
    if (result->creature.mp != 0) {
        result->creature.state_flags &= ~ACTOR_MP_EMPTY;
    }

    if (destination == 0) {
        set_monster_sprite_clut_by_class(result);
    }
    if (result->creature.carried_item.kind != ITEM_KIND_NONE && !(result->creature.carried_item.flags & ITEM_IN_USE)) {
        CLEAR_ITEM_ENTRY(&result->creature.carried_item);
    }

    /* If only the donor has a hut slot, the result inherits it even in a preview. */
    hut_action = HUT_UNCHANGED;
    if (result->creature.town_monster_slot < TOWN_MONSTER_COUNT) {
        hut_action = donor->creature.town_monster_slot < TOWN_MONSTER_COUNT
            ? CLEAR_DONOR_SLOT : HUT_UNCHANGED;
    } else if (donor->creature.town_monster_slot < TOWN_MONSTER_COUNT) {
        result->creature.town_monster_slot = donor->creature.town_monster_slot;
        result->creature.taken_from_hut = 1;
        hut_action = TRANSFER_DONOR_SLOT;
    }

    /* Only live fusion removes the donor and updates the hut table. */
    if (destination == 0) {
        s16 familiar_slot;
        DungeonItemEntry *donor_item;
        SpriteFrameState *donor_sprite;

        mark_linked_manoevas_to_leave(donor);
        /*
         * BUG: A frogged donor has species 0x2E, but its familiar sprite slot is keyed by its saved native
         * species. Releasing 0x2E leaks that slot and can prevent deployment of another species.
         * Use the saved native species to release the slot.
         * Found and documented by the Azure Dreams community
         * (adrando.com/guide/bugs.html).
         */
        decrement_monster_entry_count(donor->creature.species, MONSTER_SLOT_FAMILIAR);
        familiar_slot = find_player_familiar_slot(donor);
        donor_item = ((PlayerRecord *)primary_actor_record)->familiar_items[familiar_slot];
        donor_sprite = NODE_HEADER(donor)->sprite;
        update_map_cell_flags_with_item_limit(donor_sprite->tile_x, donor_sprite->tile_y,
            donor->creature.state_flags & ACTOR_PLAYER_SIDE
                ? TILE_PLAYER_SIDE_COUNT_MASK : TILE_OTHER_SIDE_COUNT_MASK);
        unlink_entity_node(donor);

        if (hut_action == TRANSFER_DONOR_SLOT) {
            GAME_STATE->town_monster_entries[donor->creature.town_monster_slot].subtype = result->creature.species;
            donor->creature.town_monster_slot = TOWN_MONSTER_NONE;
        } else if (hut_action == CLEAR_DONOR_SLOT) {
            CLEAR_ITEM_ENTRY(&GAME_STATE->town_monster_entries[donor->creature.town_monster_slot]);
        }

        /* Release the inventory link and the saved familiar record. */
        familiar_slot = find_player_familiar_slot(donor);
        ((PlayerRecord *)primary_actor_record)->familiar_items[familiar_slot] = 0;
        zero_words(&familiar_record_storage[donor_item->flags & FAMILIAR_RECORD_MASK],
                   sizeof familiar_record_storage[0] / 4);
        familiar_record_slots[donor_item->flags & FAMILIAR_RECORD_MASK] = 0;
        clear_item_slot(donor_item);

        if ((result->creature.talent_flags & TALENT_KEEPS_APPEARANCE)
            && result->creature.species != MONSTER_KEWNE
            && result->creature.species != MONSTER_KEWNE_FIRST_VISIT) {
            result->creature.talent_flags &= ~TALENT_KEEPS_APPEARANCE;
        }
        NODE_MARK_REMOVE(donor);
    }
    return result;
}

