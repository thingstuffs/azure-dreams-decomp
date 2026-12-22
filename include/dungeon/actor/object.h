#ifndef DUNGEON_ACTOR_OBJECT_H
#define DUNGEON_ACTOR_OBJECT_H
#include "shared/sprite_part_command.h"
struct SpriteFrameState;

/* Prototypes of the functions defined in src/dungeon/actor/object/. */
#include "common.h"
struct ActorRecord;
s32 count_occupied_entity_slots(struct ActorRecord *entity);

/* Functions and data declared for other files. */
struct ActorRecord;
s32 has_anchor_linked_object_flag(struct ActorRecord *actor);
s32 find_actor_ring_slot_by_value(struct ActorRecord *target_actor);
void *select_object_by_flags_and_keys(struct ActorRecord *first, struct ActorRecord *second, s16 *out_mask);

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

void *create_offset_sprite_object_with_z(s16 pos_x, s16 pos_y, s16 pos_z, ActorRecord *actor);

struct ObjectPosition;

/* Linked copy of advance_object_countdown_and_invoke_handlers. */
void func_800CB570(struct TownObjectRecord *, struct ObjectPosition *, struct SpriteFrameState *);

/* Linked copies of advance_object_countdown_and_invoke_handlers. */
void func_800C68E0(struct TownObjectRecord *, struct ObjectPosition *, struct SpriteFrameState *);
void func_800C899C(struct TownObjectRecord *, struct ObjectPosition *, struct SpriteFrameState *);

void apply_entity_action_flags(ActorRecord *actor, s32 action);

struct TownPlayerRecord;
void init_radial_effects_action(struct TownPlayerRecord *player, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void initialize_busy_checked_countdown_action(struct TownPlayerRecord *player, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void initialize_interaction_fallback_action(struct TownPlayerRecord *player, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
#endif
