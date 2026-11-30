#ifndef DUNGEON_ACTOR_OBJECT_H
#define DUNGEON_ACTOR_OBJECT_H
struct SpriteFrameState;

/* Function contracts owned by src/dungeon/actor/object/ (decision 74; maintained by tools/headers). */
#include "common.h"
s32 count_occupied_entity_slots(void *entity);
s32 has_anchor_linked_object_flag(void *object);

/* Owner declarations appended by tools/headers (append-only; the lines above are hand-kept). */
struct Func8180F0F4_Obj;
s32 find_actor_ring_slot_by_value(s32 target_value);
void *select_object_by_flags_and_keys(struct Func8180F0F4_Obj *first, struct Func8180F0F4_Obj *second, s16 *out_mask);

#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
void begin_actor_fade_draw(void *object_state, void *unused_context, Rec_D_80082E80 *properties, EntityRec *status);

#include "shared/town_object.h"
void advance_object_countdown_and_invoke_handlers(TownObjectRecord *object, ObjectPosition *position, struct SpriteFrameState *sprite);
s32 has_blindness_protection(ActorRecord *entity);


void initialize_object_with_seven_tick_counter(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite);
void initialize_object_with_six_tick_counter(struct TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite);

void *create_positioned_graphic_object(s16 x, s16 y, s16 z, s16 graphic_index, s32 state_value);

extern s32 offset_sprite_object_source;
extern s32 D_800D6910[];
extern s32 D_800D6938[];
extern s32 D_800D694C[];

#endif
