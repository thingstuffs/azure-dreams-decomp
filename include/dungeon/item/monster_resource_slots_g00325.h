#ifndef DUNGEON_ITEM_MONSTER_RESOURCE_SLOTS_G00325_H
#define DUNGEON_ITEM_MONSTER_RESOURCE_SLOTS_G00325_H
/* Monster resource slots shared declarations. */

#include "common.h"
#include "engine/texture.h"


extern s8 monster_resource_cache_ids[];

/* The bank's first word is a spawn entry; the slot caches that same address at +4. */
struct ActorRecord;
typedef struct ActorRecord *(*MonsterFactory)(s16 flags, s16 tile_x, s16 tile_y, s16 height);
/* A monster module as it is read from the disc into its slot of 0x6000 bytes: the address of its spawn routine, then
 * the program. */
typedef struct MonsterModule {
    MonsterFactory spawn;
    u8 program[0x6000 - 4];
} MonsterModule;

typedef struct MonsterResourceSlot {
    u8 type; /* enum MonsterSlotType */
    u8 resource_id;
    u8 count;
    u8 cache_index;
    MonsterFactory factory;
} MonsterResourceSlot;

extern MonsterResourceSlot monster_resource_cache_slots[]; /* the six cached banks */
extern MonsterResourceSlot monster_fixed_resource_slot[]; /* the bank of type 2 */
extern MonsterResourceSlot monster_type_three_resource_entries[]; /* cached banks 4 and 5 */

/* Load addresses of the modules. The six cached banks lie one below the other, starting at slot G. */
extern MonsterModule monster_slot_e_module_base[];
extern MonsterModule monster_slot_f_module_base[];
extern MonsterModule monster_slot_g_module_base[];

MonsterFactory load_monster_code_module(s32 resource_id, MonsterResourceSlot *entry, s32 wait_for_read);

/* Functions defined in this file. */
s16 has_matching_six_slot_entry(s32 entry_id_word);

#endif
