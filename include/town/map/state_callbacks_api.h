#ifndef TOWN_MAP_STATE_CALLBACKS_API_H
#define TOWN_MAP_STATE_CALLBACKS_API_H

/* Spin by the parent's angle step until the spawn entry becomes inactive. */
struct TownObjectRecord;
struct ObjectPosition;
struct SpriteFrameState;
void spin_object_until_flag_clears(struct TownObjectRecord *object, struct ObjectPosition *unused_position,
                                   struct SpriteFrameState *sprite);

#endif
