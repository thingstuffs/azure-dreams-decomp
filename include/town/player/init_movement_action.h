#ifndef TOWN_PLAYER_INIT_MOVEMENT_ACTION_H
#define TOWN_PLAYER_INIT_MOVEMENT_ACTION_H
struct TownPlayerRecord;

struct ObjectPosition;

struct TownObjectRecord;
struct SpriteFrameState;

void init_movement_action(struct TownPlayerRecord *record, struct ObjectPosition *unused, struct SpriteFrameState *sprite);

#endif
