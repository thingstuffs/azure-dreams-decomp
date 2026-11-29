#ifndef TOWN_PERSON_PERSON_OBJECT_LIFECYCLE_G00659_H
#define TOWN_PERSON_PERSON_OBJECT_LIFECYCLE_G00659_H
/* Person object lifecycle. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_800C5ABC, CL:town/func_800C6064, PD:town/engine:800D5028. */

#include "common.h"
#include "town/scene/list_setup.h"
#include "shared/town_object.h"
/* extern */
#include "town/scene/object/unlink_scene_list_node_api.h"                      /* extern */
#include "m2c_compat.h"
#include "town/system/clear_object_status_and_dispatch_target_api.h"
#include "shared/slus_callbacks.h"
/* extern */
/* extern */

/* extern */
typedef struct S_800C3960_0 S_800C3960_0;

typedef struct {
    u8 pad0[0x0C];
    struct CollisionBounds *bounds;
    u8 pad10[0x40];
    void (*callback)(void *, void *, void *);
    u8 pad54[0x10];
    s16 field64;
    u8 pad66[0x0A];
    u8 state70;
    u8 flags71;
    s16 field72;
    s16 facing_sector;
    u8 pad76[2];
    s32 **table78;
} TargetObj;

typedef void (*FuncPtr)(void *, void *, void *);

/* extern */
struct Rec_func_8008F074_arg0;

void unlink_node_if_registered(void *block_data);
s32 classify_object_against_bounds(TownObjectRecord *, void *);
/* extern */
void clear_object_slot_and_mark_removed(void *);
void call_object_callback(S_800C3960_0 *object, ObjectPosition *context, struct SpriteFrameState *motion);

extern struct CollisionBounds D_800D5028;
extern struct CollisionBounds D_800D5040;
extern struct CollisionBounds D_800D5058;
extern s32 is_node_registered(void *);
#include "town/person/state_updates.h"

/* Functions defined in this translation unit. */
void update_object_position_or_cleanup(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *motion);
void update_object_motion_and_flags(TownObjectRecord *obj, ObjectPosition *callback_arg, SpriteFrameState *motion);
void dispatch_object_state(TownObjectRecord *object, ObjectPosition *context, SpriteFrameState *dispatch_data);
void initialize_person_object(TownObjectRecord *object, ObjectPosition *context, SpriteFrameState *animation);

#endif
