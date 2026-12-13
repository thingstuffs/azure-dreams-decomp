#ifndef DUNGEON_EFFECT_EGG_BOMB_H
#define DUNGEON_EFFECT_EGG_BOMB_H

#include "shared/entity.h"
#include "shared/dungeon_item_entries.h"

/* Body of the object that spawns and tracks the egg bomb monster. */
typedef struct EggBombBody {
    DungeonItemEntry item;
    ActorRecord *monster;
    u8 pad_08[2];
    u16 phase;
    u16 frames_left;
    s16 monster_removed;
} EggBombBody;

#endif
