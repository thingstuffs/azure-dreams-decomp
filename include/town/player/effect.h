#ifndef TOWN_PLAYER_EFFECT_H
#define TOWN_PLAYER_EFFECT_H
struct SpriteFrameState;

#include "town/player/record.h"
/* Prototypes of the functions defined in src/town/player/effect/ (one true prototype each; maintained by tools/headers). */

#include "common.h"
#include "shared/entity.h"
#include "shared/town_object.h"

struct S_800A58CC_2;

/* create_colored_scaled_effect.c */
void create_colored_scaled_effect(s32 object_id);

/* effect.c */
#include "town/player/effect/random_spawns.h"

/* fade_and_grow_effect.c */
void fade_and_grow_effect(void *record, s32 unused, struct SpriteFrameState *effect);

/* initialize_effect_and_adjust_value_g01140.c */
void initialize_effect_and_adjust_value(struct TownPlayerRecord *object, ObjectPosition *record, struct SpriteFrameState *sprite);
s32 compute_height_based_offset(ObjectPosition *state);
void update_object_view_transition(struct S_800A58CC_2 *state_arg, ObjectPosition *object);
void update_actor_effect_transition(struct TownPlayerRecord *state, ObjectPosition *actor, struct SpriteFrameState *sprite);
void update_town_movement_and_actions(TownPlayerRecord *state, ObjectPosition *table, struct SpriteFrameState *sprite);

#include "shared/sprite_frame_state.h"
void turn_entity_toward_target(struct TownPlayerRecord *entity, struct ObjectPosition *transform, SpriteFrameState *sprite);

void update_effect_record_and_dispatch(TownPlayerRecord *handler, ObjectPosition *record, struct SpriteFrameState *sprite);

typedef struct {
    s32 unk0;
    s32 unk4;
    s32 unk8;
    s32 unkC;
    s32 unk10;
    s32 unk14;
} UnkStackData;

extern UnkStackData radial_spawn_spread_extents;

#endif
