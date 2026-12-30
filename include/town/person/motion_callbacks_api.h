#ifndef TOWN_PERSON_MOTION_CALLBACKS_API_H
#define TOWN_PERSON_MOTION_CALLBACKS_API_H

/* Person callbacks for approaching an offset target and switching to a fall at the jump apex. */
struct ObjectPosition;
struct TownObjectRecord;
struct SpriteFrameState;
void move_toward_offset_target(struct TownObjectRecord *object, struct ObjectPosition *position,
                               struct SpriteFrameState *sprite);

/* Jump handler for rise_until_apex_then_advance_position. */
void rise_until_apex_then_advance_position(struct TownObjectRecord *object, struct ObjectPosition *position,
                                           struct SpriteFrameState *sprite);

#endif
