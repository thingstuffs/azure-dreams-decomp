#ifndef TOWN_EVENT_OBJECT_H
#define TOWN_EVENT_OBJECT_H
struct TownPlayerRecord;
/* Prototypes of the functions defined in src/town/event/object/. */

#include "common.h"
#include "records/Rec_D_80082E80.h"
#include "shared/town_object.h"
#include "shared/entity.h"

struct SpriteFrameState;

/* check_object_type_and_data_tag.c */
s32 check_object_type_and_data_tag(struct DungeonItemEntry *item);

/* dispatch_object_event_or_retire.c */
void dispatch_object_event_or_retire(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *sprite);

/* initialize_moving_object.c */
void initialize_moving_object(TownObjectRecord *context, TownObjectRecord *object);

/* initialize_object_action_with_default_data.c */
void initialize_object_action_with_default_data(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *sprite);

/* initialize_object_and_maybe_play_sound.c */
struct MovingCollider;
struct SpriteFrameState;
void initialize_object_and_maybe_play_sound(TownObjectRecord *object, struct MovingCollider *collider, ObjectPosition *motion, struct SpriteFrameState *unused_sprite);

/* initialize_timed_object_action.c */
#include "shared/sprite_frame_state.h"
void initialize_timed_object_action(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite);

/* select_object_value_by_height_band.c */
void select_object_value_by_height_band(TownObjectRecord *object, void *context, ObjectPosition *position, struct SpriteFrameState *sprite);

/* Functions and data declared for other files. */
/* The timer and position access view remains private to the implementation. */

void update_object_and_dispatch_actions(struct TownPlayerRecord *timer_obj, ObjectPosition *position, SpriteFrameState *sprite);

extern s32 timed_object_action_sprite_source[];

#endif
