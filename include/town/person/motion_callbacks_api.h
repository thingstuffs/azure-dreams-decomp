#ifndef TOWN_PERSON_MOTION_CALLBACKS_API_H
#define TOWN_PERSON_MOTION_CALLBACKS_API_H

/* Functions and data declared for other files. */
struct ObjectPosition;
struct TownObjectRecord;
struct SpriteFrameState;
void move_toward_offset_target(struct TownObjectRecord *object, struct ObjectPosition *position, struct SpriteFrameState *sprite);

/* Countdown handler for advance_object_countdown_and_invoke_handlers. */
void D_800C84B8(struct TownObjectRecord *object, struct ObjectPosition *position, struct SpriteFrameState *sprite);
/* Jump handler for rise_until_apex_then_advance_position. */
void rise_until_apex_then_advance_position(struct TownObjectRecord *object, struct ObjectPosition *position, struct SpriteFrameState *sprite);
/* Upward reaction handler for rise_until_apex_then_advance_position. */
void D_800CE780(struct TownObjectRecord *object, struct ObjectPosition *position, struct SpriteFrameState *sprite);
/* Bounce handler for rise_until_apex_then_advance_position. */
void person_bounce_handler_address(struct TownObjectRecord *object, struct ObjectPosition *position, struct SpriteFrameState *sprite);

#endif
