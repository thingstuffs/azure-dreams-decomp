#ifndef TOWN_PERSON_STATE_CALLBACKS_API_H
#define TOWN_PERSON_STATE_CALLBACKS_API_H

/* Functions and data declared for other files. */
struct TownObjectRecord;
void advance_person_state_value(struct TownObjectRecord *object);
void update_person_countdown_state(struct TownObjectRecord *object);

struct ObjectPosition;
struct SpriteFrameState;
/* Timed reaction handler for wait_then_choose_direction. */
void D_800C97F4(struct TownObjectRecord *object, struct ObjectPosition *position, struct SpriteFrameState *sprite, int update_arg);
/* Bounded motion handler for advance_mother_event_bounded_motion. */
void D_800C9864(struct TownObjectRecord *object, struct ObjectPosition *position, struct SpriteFrameState *sprite);

#endif
