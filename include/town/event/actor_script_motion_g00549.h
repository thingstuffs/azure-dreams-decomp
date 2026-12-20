#include "shared/town_object.h"

#ifndef TOWN_EVENT_ACTOR_SCRIPT_MOTION_G00549_H
#define TOWN_EVENT_ACTOR_SCRIPT_MOTION_G00549_H
#include "town.h"

struct ObjectPosition;
struct SpriteFrameState;
/* inferred-strong actor_script_motion_g00549; shared declarations. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_8009DB64. */

#include "common.h"
#include "town/player/scene_action_setup.h"
#include "town/scene/collision.h"
#include "records/Rec_D_800CFCB4.h"
#include "shared/position_query.h"
#include "shared/town_state.h"
struct Actor;
struct Motion;
struct Subject;

typedef struct {
    void (*func0)(void *, MovingCollider *, ObjectPosition *, struct SpriteFrameState *);
    void *pad_04[5];
    void (*func18)(void *, MovingCollider *, ObjectPosition *, struct SpriteFrameState *);
} TownVtable;

typedef struct {
    u8 pad_00[0x58];
    TownVtable *vtable;
} TownObject;

extern void D_800924EC(void *context, EntityRec *entity, s32 update_arg);
extern s32 D_800CFCCC;
extern s32 selected_face_owner_flag_indices[];
extern void actor_surface_callback_address(TownObjectRecord *actor, MovingCollider *subject, ObjectPosition *motion, struct SpriteFrameState *context);
extern void actor_output_update_address(TownObjectRecord *state_owner, MovingCollider *update_target, ObjectPosition *update_context, struct SpriteFrameState *output);


/* Functions defined in this translation unit. */
s32 dispatch_active_town_object_script(TownObjectRecord *object, MovingCollider *owner, ObjectPosition *context, struct SpriteFrameState *extra_ptr);

#endif
