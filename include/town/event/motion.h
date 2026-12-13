#ifndef TOWN_EVENT_MOTION_H
#define TOWN_EVENT_MOTION_H
#include "shared/sprite_frame_state.h"
struct TownPlayerRecord;
/* Prototypes of the functions defined in src/town/event/motion/ (one true prototype each; maintained by tools/headers). */

#include "common.h"
#include "records/Rec_D_800CFCB4.h"
#include "shared/town_object.h"
#include "records/Rec_func_8009B828_arg0.h"
#include "shared/entity.h"
#include "shared/position_views.h"
#include "shared/town_state.h"

struct MovingCollider;
struct Actor;
struct Motion;
struct Subject;

/* initialize_heading_motion.c */
struct MovingCollider;
void initialize_heading_motion(TownObjectRecord *owner, struct MovingCollider *object, ObjectPosition *motion);

/* initialize_target_motion.c */
void initialize_target_motion(TownObjectRecord *owner, struct MovingCollider *target, ObjectPosition *parameters, SpriteFrameState *sprite);

/* initialize_target_motion_state.c */
void initialize_target_motion_state(TownObjectRecord *state, struct MovingCollider *status, ObjectPosition *values, struct SpriteFrameState *unused_sprite);

/* set_actor_motion_state.c */
void set_actor_motion_state(TownObjectRecord *object, Rec_D_800CFCB4 *state, struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);

/* update_actor_with_controlled_motion.c */
struct SpriteFrameState;
void update_actor_with_controlled_motion(TownObjectRecord *actor, struct MovingCollider *subject, ObjectPosition *motion, struct SpriteFrameState *context);

/* update_input_motion_and_action.c */
void update_input_motion_and_action(struct TownPlayerRecord *controller, ObjectPosition *object, struct SpriteFrameState *sprite);

/* update_motion_and_handle_terrain_contact.c */
void update_motion_and_handle_terrain_contact(TownObjectRecord *object, struct MovingCollider *collision, ObjectPosition *motion, s32 callback_arg);

/* update_motion_toward_shared_target.c */
void update_motion_toward_shared_target(TownObjectRecord *state, struct MovingCollider *context, ObjectPosition *motion, struct SpriteFrameState *sprite);

/* update_motion_toward_town_target.c */
void update_motion_toward_town_target(TownObjectRecord *state, struct MovingCollider *context, ObjectPosition *motion, struct SpriteFrameState *sprite);

typedef struct MotionDelta {
    u16 x;
    u16 y;
} MotionDelta;

extern MotionDelta D_800CFDF0[];
extern MotionDelta D_800CFE08[];

#endif
