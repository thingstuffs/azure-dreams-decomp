#ifndef TOWN_PERSON_MOTION_CALLBACKS_API_H
#define TOWN_PERSON_MOTION_CALLBACKS_API_H

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
struct ObjectPosition;
struct TownObjectRecord;
struct SpriteFrameState;
void move_toward_offset_target(struct TownObjectRecord *object, struct ObjectPosition *position, struct SpriteFrameState *finish_arg);

/* Countdown handler for advance_object_countdown_and_invoke_handlers. */
void D_800C84B8(struct TownObjectRecord *object, struct ObjectPosition *position, struct SpriteFrameState *sprite);
/* Jump handler for rise_until_apex_then_advance_position. */
void D_800C8788(struct TownObjectRecord *object, struct ObjectPosition *position, struct SpriteFrameState *sprite);
/* Upward reaction handler for rise_until_apex_then_advance_position. */
void D_800CE780(struct TownObjectRecord *object, struct ObjectPosition *position, struct SpriteFrameState *sprite);
/* Bounce handler for rise_until_apex_then_advance_position. */
void person_bounce_handler_address(struct TownObjectRecord *object, struct ObjectPosition *position, struct SpriteFrameState *sprite);

#endif
