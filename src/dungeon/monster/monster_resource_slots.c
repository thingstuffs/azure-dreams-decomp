#include "dungeon/monster/monster_resource_slots.h"
#include "dungeon/item.h"
#include "shared/monster_ids.h"
#include "engine/texture.h"

#define BELDO_LARGE_BANK_COUNT 3
#define GHOSH_BANK_COUNT 2
#define MONSTER_CACHED_SLOTS 6

/* Return whether one of six entries matches the ID, treating 0x39 as 2. */
s16 is_monster_bank_cached(s32 entry_id) {
    s16 match_id = entry_id;
    MonsterResourceSlot *entry = monster_resource_cache_slots;
    s16 index;

    if (match_id == MONSTER_KEWNE_FIRST_VISIT)
        match_id = MONSTER_KEWNE;
    for (index = 0; index < MONSTER_CACHED_SLOTS; index++, entry++) {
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
    MonsterResourceSlot *reserved_slot;
    s32 slot_type;
    s32 match_id;
    s32 short_id;
    s16 slot_id;
    s16 saved_type;
    s32 slot_index;
    MonsterResourceSlot *candidate;
    MonsterResourceSlot *entry;
    slot_id = requested_id;
    candidate = NULL;
    saved_type = requested_type;
    slot_type = requested_type;
    short_id = requested_id;
    short_id = (s16)short_id;
    if (short_id == MONSTER_BELDO_LARGE) {
        MonsterResourceSlot *table;
        table = monster_resource_cache_slots;
        reserved_slot = table + MONSTER_CACHE_BELDO_LARGE;
        table[MONSTER_CACHE_BELDO_LARGE].resource_id = MONSTER_RESOURCE_FREE;
        monster_resource_cache_ids[MONSTER_CACHE_BELDO_LARGE] = 0;
        monster_resource_cache_ids[1] = 0;
        monster_resource_cache_ids[MONSTER_CACHE_FIRST] = 0;
        return reserved_slot;
    }
    match_id = MONSTER_GHOSH;
    if (short_id == MONSTER_GHOSH) {
        MonsterResourceSlot *table;
        table = monster_resource_cache_slots;
        reserved_slot = table + MONSTER_CACHE_GHOSH;
        table[MONSTER_CACHE_GHOSH].resource_id = MONSTER_RESOURCE_FREE;
        monster_resource_cache_ids[MONSTER_CACHE_GHOSH] = 0;
        monster_resource_cache_ids[MONSTER_CACHE_FIRST] = 0;
        return reserved_slot;
    }
    if (short_id == MONSTER_KEWNE_FIRST_VISIT)
        slot_id = MONSTER_KEWNE;
    if ((s16)slot_type == MONSTER_SLOT_FAMILIAR) {
        entry = monster_resource_cache_slots + MONSTER_CACHE_FAMILIAR_FIRST;
        slot_index = MONSTER_CACHE_FAMILIAR_FIRST;
    } else {
        if ((s16)slot_type == MONSTER_SLOT_SUMMONED) {
            MonsterResourceSlot *slot_result;
            slot_result = monster_fixed_resource_slot;
            return slot_result;
        }
        entry = monster_resource_cache_slots;
        if (entry[MONSTER_CACHE_BELDO_LARGE].resource_id == MONSTER_BELDO_LARGE) {
            entry += BELDO_LARGE_BANK_COUNT;
            slot_index = BELDO_LARGE_BANK_COUNT;
        } else {
            slot_index = MONSTER_CACHE_FIRST;
            if (entry[MONSTER_CACHE_GHOSH].resource_id == MONSTER_GHOSH) {
                entry += GHOSH_BANK_COUNT;
                slot_index = GHOSH_BANK_COUNT;
            }
        }
    }
    goto scan;
return_type_two:
    monster_resource_cache_ids[MONSTER_CACHE_SUMMONED] = 0;
    slot_result_2 = entry;
    return slot_result_2;
scan:
    if (slot_index < MONSTER_CACHED_SLOTS) {
        s32 type_one;
        s32 type_three;
        u8 resource_id;
        slot_type = saved_type;
        type_one = MONSTER_SLOT_FLOOR;
        type_three = MONSTER_SLOT_FAMILIAR;
        match_id = slot_id;
        do {
            if (((slot_type != type_one) && (slot_type != type_three)) || (entry->type == slot_type)) {
                resource_id = entry->resource_id;
                if ((resource_id == MONSTER_RESOURCE_FREE) || (resource_id == match_id)) {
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
        } while (slot_index < MONSTER_CACHED_SLOTS);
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
        entry_index = MONSTER_CACHE_FAMILIAR_FIRST;
    } else if (entry_type == MONSTER_SLOT_SUMMONED) {
        return monster_fixed_resource_slot;
    } else if (monster_resource_cache_slots[MONSTER_CACHE_BELDO_LARGE].resource_id == MONSTER_BELDO_LARGE) {
        entry = monster_resource_cache_slots + BELDO_LARGE_BANK_COUNT;
        entry_index = BELDO_LARGE_BANK_COUNT;
    } else if (monster_resource_cache_slots[MONSTER_CACHE_GHOSH].resource_id == MONSTER_GHOSH) {
        entry = monster_resource_cache_slots + GHOSH_BANK_COUNT;
        entry_index = GHOSH_BANK_COUNT;
    } else {
        entry = monster_resource_cache_slots;
        entry_index = MONSTER_CACHE_FIRST;
    }

    if (entry_index < MONSTER_CACHED_SLOTS) {
        entry_type = raw_type;
        do {
            if ((entry_type == MONSTER_SLOT_FLOOR || entry_type == MONSTER_SLOT_FAMILIAR) &&
                entry->type != entry_type) {
                return NULL;
            }
            if (entry->resource_id == entry_id) {
                return entry;
            }
            next_index = entry_index + 1;
            entry_index = next_index;
            entry++;
        } while (next_index < MONSTER_CACHED_SLOTS);
    }
    return NULL;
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
        for (slot = 0; slot < MONSTER_CACHED_SLOTS; slot++, entry++) {
            u8 entry_type = entry->type;
            s16 entry_id;

            if (entry_type == requested_type && (entry_id = entry->resource_id, entry_id == match_id)) {
                if (entry->ref_count > 0) {
                    if (entry_type != MONSTER_SLOT_FLOOR) {
                        if (--entry->ref_count <= 0) {
                            entry->resource_id = MONSTER_RESOURCE_FREE;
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
