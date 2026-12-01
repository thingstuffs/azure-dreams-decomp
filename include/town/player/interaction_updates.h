#ifndef TOWN_PLAYER_INTERACTION_UPDATES_H
#define TOWN_PLAYER_INTERACTION_UPDATES_H

struct ObjectPosition;
struct TileObject;
struct TownObjectRecord;

void update_actor_movement_and_interaction(void *actor, struct ObjectPosition *position, struct TileObject *context);
void update_actor_position_and_interaction(struct TownObjectRecord *actor, struct ObjectPosition *body, struct TileObject *context);

#endif
