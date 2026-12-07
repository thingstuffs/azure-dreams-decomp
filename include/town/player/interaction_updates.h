#ifndef TOWN_PLAYER_INTERACTION_UPDATES_H
#define TOWN_PLAYER_INTERACTION_UPDATES_H
struct TownPlayerRecord;

struct ObjectPosition;
struct SpriteFrameState;
struct TownObjectRecord;

void update_actor_movement_and_interaction(struct TownPlayerRecord *actor, struct ObjectPosition *position, struct SpriteFrameState *context);
void update_actor_position_and_interaction(struct TownPlayerRecord *actor, struct ObjectPosition *body, struct SpriteFrameState *context);

#endif
