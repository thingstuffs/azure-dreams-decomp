#ifndef DUNGEON_ACTOR_OBJECT_H
#define DUNGEON_ACTOR_OBJECT_H
#include "shared/sprite_part_command.h"
struct SpriteFrameState;

/* Function contracts owned by src/dungeon/actor/object/ (decision 74; maintained by tools/headers). */
#include "common.h"
s32 count_occupied_entity_slots(void *entity);

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
struct ActorRecord;
s32 has_anchor_linked_object_flag(struct ActorRecord *object);
struct Func8180F0F4_Obj;
s32 find_actor_ring_slot_by_value(struct ActorRecord *target_actor);
void *select_object_by_flags_and_keys(struct Func8180F0F4_Obj *first, struct Func8180F0F4_Obj *second, s16 *out_mask);

#include "shared/entity.h"
#include "dungeon/actor/lifecycle.h"

#include "shared/town_object.h"
void advance_object_countdown_and_invoke_handlers(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *sprite);
s32 has_blindness_protection(ActorRecord *entity);


void initialize_object_with_seven_tick_counter(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void initialize_object_with_six_tick_counter(struct TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite);

void *create_positioned_graphic_object(s16 x, s16 y, s16 z, s16 graphic_index, s32 state_value);

extern SpritePartCommand offset_sprite_object_source;
extern s32 short_countdown_heading_entries[];
extern s32 long_countdown_heading_entries[];

struct AlternatingShadeBody;
void D_80026E3C(struct AlternatingShadeBody *, s32, struct SpriteFrameState *);
struct OffsetSpritePulseBody;
void D_80027164(struct OffsetSpritePulseBody *, ObjectPosition *, struct SpriteFrameState *);

void *create_offset_sprite_object_with_z(s16 pos_x, s16 pos_y, s16 pos_z, ActorRecord *source);

struct ObjectPosition;

/* Linked copy of advance_object_countdown_and_invoke_handlers. */
void func_800CB570(struct TownObjectRecord *, struct ObjectPosition *, struct SpriteFrameState *);

/* Linked copies of advance_object_countdown_and_invoke_handlers. */
void func_800C68E0(struct TownObjectRecord *, struct ObjectPosition *, struct SpriteFrameState *);
void func_800C899C(struct TownObjectRecord *, struct ObjectPosition *, struct SpriteFrameState *);

void apply_entity_action_flags(ActorRecord *object, s32 action);

#endif
