#ifndef TOWN_PERSON_OBJECT_SETUP_H
#define TOWN_PERSON_OBJECT_SETUP_H
struct TownObjectRecord;
struct SpriteFrameState;

#include "common.h"
#include "shared/town_object.h"
#include "shared/entity.h"

s16 get_cached_or_coordinate_transform_value(TownObjectRecord *object, ObjectPosition *position);
void apply_object_setup_update(TownObjectRecord *object, ObjectPosition *callback_arg_1, struct SpriteFrameState *callback_arg_2);
struct EntityRec;
void advance_object_position(TownObjectRecord *context, struct ObjectPosition *object, struct SpriteFrameState *finish_arg);

struct TownObjectRecord;
void initialize_two_value_adjustment_action(struct TownObjectRecord *actor, struct ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void initialize_reaction_movement(struct TownObjectRecord *object, struct ObjectPosition *position, struct SpriteFrameState *sprite);

void start_adjustment_when_timer_ends(struct TownObjectRecord *object, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void restart_reaction_when_timer_ends(struct TownObjectRecord *object, struct ObjectPosition *position, struct SpriteFrameState *sprite);

struct Rec_D_800CFCB4;

void initialize_reaction_context(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *state);
void initialize_record_from_table_index(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *state);

void initialize_person_resources(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *state);

void D_800C9AD4(struct TownObjectRecord *, ObjectPosition *, struct SpriteFrameState *);
extern s32 person_resource_state_handlers[];
extern s32 person_resource_heading_entries[];
extern s32 reaction_movement_heading_entries[];
extern s32 input_flag_object_heading_entries[];
#endif
