#ifndef TOWN_MAP_STATE_CALLBACKS_API_H
#define TOWN_MAP_STATE_CALLBACKS_API_H

/* Functions and data declared for other files. */
struct TownObjectRecord;
struct ObjectPosition;
struct SpriteFrameState;
void spin_object_until_flag_clears(struct TownObjectRecord *object, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite);

#endif
