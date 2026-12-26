#ifndef DUNGEON_ITEM_MONSTER_SLOT_TYPES_H
#define DUNGEON_ITEM_MONSTER_SLOT_TYPES_H

/* MonsterResourceSlot.type: who the slot keeps the code module of a monster for. */
enum MonsterSlotType {
    MONSTER_SLOT_FLOOR = 1,    /* the monsters of the floor: slots 0 to 3; the larger modules of species 0x31 and 0x38 lie over the first two or three */
    MONSTER_SLOT_SUMMONED = 2, /* monster_fixed_resource_slot, for one monster that an item or an effect brings in */
    MONSTER_SLOT_FAMILIAR = 3  /* the familiars: slots 4 and 5 */
};

#endif
