#ifndef TOWN_PERSON_MOTHER_EVENT_MOTION_G00670_H
#define TOWN_PERSON_MOTHER_EVENT_MOTION_G00670_H
/* shared declarations for mother event motion. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/engine@4A4DC, CL:town/func_800CA30C, CL:town/func_800CA364, CL:town/func_800CA490, PD:town/engine:80113220. */

#include "common.h"
#include "town/scene/collision.h"
#include "town/person.h"
#include "shared/town_object.h"
#include "town/person/object/initialize_object_entries_api.h"

extern void func_800C7C3C(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *update_arg);
#include "town/person/object_setup.h"
void D_800C7604(TownObjectRecord *, ObjectPosition *, SpriteFrameState *, s32);
extern s32 mother_event_idle_heading_entries[];

extern s32 mother_event_object_entries[];
extern void D_800C78A8(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *update_arg);

extern s32 mother_event_ticks; /* frames left in the mother event pause or step */

/* Functions defined in this translation unit. */
void apply_mother_event_motion_offset(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *update_arg);
void reset_mother_event_callback_on_expiry(TownObjectRecord *object, ObjectPosition *motion, SpriteFrameState *init_data, s32 check_arg);
void choose_mother_event_direction(TownObjectRecord *entity, ObjectPosition *bounds_arg, SpriteFrameState *context);
void start_mother_event_ticks(TownObjectRecord *object, ObjectPosition *unused, SpriteFrameState *init_data);


#endif
