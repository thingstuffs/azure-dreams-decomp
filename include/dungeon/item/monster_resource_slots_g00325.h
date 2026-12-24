#ifndef DUNGEON_ITEM_MONSTER_RESOURCE_SLOTS_G00325_H
#define DUNGEON_ITEM_MONSTER_RESOURCE_SLOTS_G00325_H
/* Monster resource slots shared declarations. */

#include "common.h"
#include "engine/texture.h"


extern s8 monster_resource_cache_ids[];

/* The bank's first word is a spawn entry; the slot caches that same address at +4. */
struct ActorRecord;
typedef struct ActorRecord *(*MonsterFactory)(s16 flags, s16 tile_x, s16 tile_y, s16 height);
typedef struct MonsterResourceSlot {
    u8 type;
    u8 resource_id;
    u8 count;
    u8 cache_index;
    MonsterFactory factory;
} MonsterResourceSlot;

extern MonsterResourceSlot monster_resource_cache_slots[]; /* the six cached banks */
extern MonsterResourceSlot monster_fixed_resource_slot[]; /* the bank of type 2 */
extern MonsterResourceSlot monster_type_three_resource_entries[]; /* cached banks 4 and 5 */

MonsterFactory load_monster_code_module(s32 resource_id, MonsterResourceSlot *entry, s32 wait_for_read);

/* Functions defined in this file. */
s16 has_matching_six_slot_entry(s32 entry_id_word);

#endif
