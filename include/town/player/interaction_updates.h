#ifndef TOWN_PLAYER_INTERACTION_UPDATES_H
#define TOWN_PLAYER_INTERACTION_UPDATES_H
struct TownPlayerRecord;

struct ObjectPosition;
struct SpriteFrameState;
struct TownObjectRecord;

void update_actor_movement_and_interaction(struct TownPlayerRecord *actor, struct ObjectPosition *position,
                                           struct SpriteFrameState *sprite);
void update_actor_position_and_interaction(struct TownPlayerRecord *actor, struct ObjectPosition *position,
                                           struct SpriteFrameState *sprite);
/* An action routine installed in the player body; no C definition yet. */
void update_threshold_object_with_interaction(struct TownPlayerRecord *actor, struct ObjectPosition *position,
                                              struct SpriteFrameState *sprite);

#endif
