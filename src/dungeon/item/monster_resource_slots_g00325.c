#include "dungeon/item/monster_resource_slots_g00325.h"
#include "dungeon/item.h"
#include "shared/monster_ids.h"
#include "engine/texture.h"


/* Return whether one of six entries matches the ID, treating 0x39 as 2. */
s16 is_monster_bank_cached(s32 entry_id)
{
    s16 match_id = entry_id;
    MonsterResourceSlot *entry = monster_resource_cache_slots;
    s16 index;

    if (match_id == MONSTER_KEWNE_FIRST_VISIT)
        match_id = MONSTER_KEWNE;
    for (index = 0; index < 6; index++, entry++) {
        if (entry->resource_id != match_id) {
            continue;
        }
        return 1;
    }
    return 0;
}

/* Returns the resource slot for a monster: a set one for summons and two special species, else a matching or free
 * one, or NULL. */
MonsterResourceSlot *find_or_retain_sprite_resource_slot(s32 requested_id, s32 requested_type) {
    MonsterResourceSlot *slot_result_2;
    MonsterResourceSlot *result;
    s32 slot_type;
    s32 match_id;
    s32 short_id;
    s16 slot_id;
    s16 saved_type;
    s32 slot_index;
    MonsterResourceSlot *candidate;
    MonsterResourceSlot *entry;
    slot_id = requested_id;
    candidate = 0;
    saved_type = requested_type;
    slot_type = requested_type;
    short_id = requested_id;
    short_id = (s16)short_id;
    if (short_id == MONSTER_BELDO_LARGE) {
        MonsterResourceSlot *table;
        table = monster_resource_cache_slots;
        result = table + 2;
        table[2].resource_id = 0;
        monster_resource_cache_ids[2] = 0;
        monster_resource_cache_ids[1] = 0;
        monster_resource_cache_ids[0] = 0;
        return result;
    }
    match_id = MONSTER_GHOSH;
    if (short_id == MONSTER_GHOSH) {
        MonsterResourceSlot *table;
        table = monster_resource_cache_slots;
        result = table + 1;
        table[1].resource_id = 0;
        monster_resource_cache_ids[1] = 0;
        monster_resource_cache_ids[0] = 0;
        return result;
    }
    if (short_id == MONSTER_KEWNE_FIRST_VISIT)
        slot_id = MONSTER_KEWNE;
    if ((s16)slot_type == MONSTER_SLOT_FAMILIAR) {
        entry = monster_resource_cache_slots + 4;
        slot_index = 4;
    } else {
        if ((s16)slot_type == MONSTER_SLOT_SUMMONED) {
            MonsterResourceSlot *slot_result;
            slot_result = monster_fixed_resource_slot;
            return slot_result;
        }
        entry = monster_resource_cache_slots;
        if (entry[2].resource_id == MONSTER_BELDO_LARGE) {
            entry += 3;
            slot_index = 3;
        } else {
            slot_index = 0;
            if (entry[1].resource_id == MONSTER_GHOSH) {
                entry += 2;
                slot_index = 2;
            }
        }
    }
    goto scan;
return_type_two:
    monster_resource_cache_ids[6] = 0;
    slot_result_2 = entry;
    return slot_result_2;
scan:
    if (slot_index < 6) {
        s32 type_one;
        s32 type_three;
        u8 entry_value;
        slot_type = saved_type;
        type_one = MONSTER_SLOT_FLOOR;
        type_three = MONSTER_SLOT_FAMILIAR;
        match_id = slot_id;
        do {
            if (((slot_type != type_one) && (slot_type != type_three)) || (entry->type == slot_type)) {
                entry_value = entry->resource_id;
                if ((entry_value == 0) || (entry_value == match_id)) {
                    if (slot_type == MONSTER_SLOT_SUMMONED) {
                        goto return_type_two;
                    }
                    candidate = entry;
                    if ((entry->resource_id == match_id) || (monster_resource_cache_ids[slot_index] == match_id))
                        break;
                }
            } else
                break;
            slot_index++;
            entry++;
        } while (slot_index < 6);
    }
    if (candidate)
        retain_sprite_resource_in_cache(slot_id);
    return candidate;
}

/* Returns the fixed slot for a summoned monster, else the monster resource slot that holds the species, or NULL. */
MonsterResourceSlot *find_monster_entry_by_type_and_id(s16 entry_id, s32 entry_type) {
    s16 entry_index;
    MonsterResourceSlot *entry;
    s16 next_index;
    s16 raw_type;

    raw_type = entry_type;
    entry_type <<= 16;
    entry_type >>= 16;
    if (entry_type == MONSTER_SLOT_FAMILIAR) {
        entry = monster_type_three_resource_entries;
        entry_index = 4;
    } else if (entry_type == MONSTER_SLOT_SUMMONED) {
        return monster_fixed_resource_slot;
    } else if (monster_resource_cache_slots[2].resource_id == MONSTER_BELDO_LARGE) {
        entry = monster_resource_cache_slots + 3;
        entry_index = 3;
    } else if (monster_resource_cache_slots[1].resource_id == MONSTER_GHOSH) {
        entry = monster_resource_cache_slots + 2;
        entry_index = 2;
    } else {
        entry = monster_resource_cache_slots;
        entry_index = 0;
    }

    if (entry_index < 6) {
        entry_type = raw_type;
        do {
            if ((entry_type == MONSTER_SLOT_FLOOR || entry_type == MONSTER_SLOT_FAMILIAR) && entry->type != entry_type) {
                return 0;
            }
            if (entry->resource_id == entry_id) {
                return entry;
            }
            next_index = entry_index + 1;
            entry_index = next_index;
            entry++;
        } while (next_index < 6);
    }
    return 0;
}

/* Decrements a matching type-3 entry's count and clears it when exhausted. */
void decrement_monster_entry_count(s16 requested_id, s16 requested_type) {
    s16 slot;
    s16 match_id = requested_id;
    MonsterResourceSlot *entry = monster_resource_cache_slots;

    if (requested_id == MONSTER_KEWNE_FIRST_VISIT) {
        match_id = MONSTER_KEWNE;
    }

    if (requested_type == MONSTER_SLOT_FLOOR || requested_type == MONSTER_SLOT_FAMILIAR) {
        for (slot = 0; slot < 6; slot++, entry++) {
            u8 entry_type = entry->type;
            s16 entry_id;

            if (entry_type == requested_type && (entry_id = entry->resource_id, entry_id == match_id)) {
                if ((s8)entry->ref_count > 0) {
                    if (entry_type != MONSTER_SLOT_FLOOR) {
                        if ((s8)--entry->ref_count <= 0) {
                            entry->resource_id = 0;
                            entry->ref_count = 0;
                            if (is_monster_bank_cached(entry_id) == 0) {
                                mark_sprite_resource_for_purge(entry_id);
                                return;
                            }
                        }
                    }
                }
                return;
            }
        }
    }
}
