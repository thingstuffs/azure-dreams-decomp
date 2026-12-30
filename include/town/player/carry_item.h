#ifndef TOWN_PLAYER_CARRY_ITEM_H
#define TOWN_PLAYER_CARRY_ITEM_H
struct TownPlayerRecord;

#include "common.h"

struct ObjectPosition;
struct SpriteFrameState;

/* The node supplies position and sprite; the lookup only reads record. */
struct DungeonItemEntry *get_linked_carry_item_data(struct TownPlayerRecord *player,
                                                    struct ObjectPosition *unused_position,
                                                    struct SpriteFrameState *unused_sprite);
struct DungeonItemEntry *plt_carry_on_chk_ext(void);
#include "town/player/item.h"

#endif
