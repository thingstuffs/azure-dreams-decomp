#ifndef DUNGEON_ITEM_MONSTER_RESOURCE_SLOTS_G00325_H
#define DUNGEON_ITEM_MONSTER_RESOURCE_SLOTS_G00325_H
/* Monster resource slots shared declarations. */

#include "common.h"
#include "engine/texture.h"


extern s8 monster_resource_cache_ids[];

/* The bank's first word is a spawn entry; a load that waits for the read also stores it in the slot (factory). */
struct ActorRecord;
typedef struct ActorRecord *(*MonsterFactory)(s16 flags, s16 tile_x, s16 tile_y, s16 height);
/* A monster module as it is read from the disc into a slot of 0x6000 bytes (the modules 0x31 and 0x38 are two and three
 * slots long): the address of its spawn routine, then the program. */
typedef struct MonsterModule {
    MonsterFactory spawn;
    u8 program[0x6000 - 4];
} MonsterModule;

typedef struct MonsterResourceSlot {
    u8 type; /* enum MonsterSlotType */
    u8 resource_id;
    s8 ref_count;
    u8 cache_index;
    MonsterFactory factory;
} MonsterResourceSlot;

/* MonsterResourceSlot.resource_id holds a loaded species ID or a free slot marker. */
enum MonsterResourceId {
    MONSTER_RESOURCE_FREE = 0, /* The slot has no assigned monster module and can accept a new resource */
};

extern MonsterResourceSlot monster_resource_cache_slots[]; /* the six cached banks */
extern MonsterResourceSlot monster_fixed_resource_slot[]; /* the bank of type 2 */
extern MonsterResourceSlot monster_type_three_resource_entries[]; /* cached banks 4 and 5 */

/* Load addresses of the modules. The six cached banks lie one below the other, starting at slot G. */
extern MonsterModule monster_slot_e_module_base[];
extern MonsterModule monster_slot_f_module_base[];
extern MonsterModule monster_slot_g_module_base[];

MonsterFactory load_monster_code_module(s32 resource_id, MonsterResourceSlot *entry, s32 wait_for_read);

s16 is_monster_bank_cached(s32 entry_id);

/* The wait_for_read argument controls how load_monster_code_module handles a cache miss. */
enum MonsterModuleLoadMode {
    MONSTER_MODULE_QUEUE = 0, /* Start the module read and let the caller wait for completion */
    MONSTER_MODULE_WAIT = 1, /* Finish the read and return the monster spawn function */
};

/* These indices locate reserved banks in monster_resource_cache_slots and monster_resource_cache_ids. */
enum MonsterCacheIndex {
    MONSTER_CACHE_FIRST = 0, /* Floor searches start here when no oversized module occupies the first banks */
    MONSTER_CACHE_GHOSH = 1, /* Ghosh loads here and also occupies the first bank */
    MONSTER_CACHE_BELDO_LARGE = 2, /* Large Beldo loads here and occupies all three leading banks */
    MONSTER_CACHE_FAMILIAR_FIRST = 4, /* Familiar searches begin at the first of the last two cached banks */
    MONSTER_CACHE_FLOOR_SLOTS = 4, /* Banks for the monsters of the floor; those of the familiars follow */
    MONSTER_CACHE_SUMMONED = 6, /* The separate summoned bank follows the six searchable banks */
};

/* Numbers of MonsterResourceSlot records reserved for floor monsters and familiars. */
enum MonsterSlotCapacity {
    MONSTER_FAMILIAR_SLOTS = 2, /* Reserve slots for both familiars before the fixed summon slot */
};

#endif
