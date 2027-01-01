#ifndef DUNGEON_EFFECT_EGG_BOMB_H
#define DUNGEON_EFFECT_EGG_BOMB_H

#include "shared/entity.h"
#include "shared/dungeon_item_entries.h"

enum EggBombPhase {
    EGG_BOMB_SUMMON = 0,
    EGG_BOMB_WAIT = 1,
    EGG_BOMB_QUEUE_ACTION = 2
};

/* Body of the object that spawns and tracks the egg bomb monster. */
typedef struct EggBombBody {
    DungeonItemEntry item;
    ActorRecord *monster;
    u8 pad_08[2];
    s16 phase;
    s16 frames_left;
    s16 monster_removed;
} EggBombBody;

#endif
