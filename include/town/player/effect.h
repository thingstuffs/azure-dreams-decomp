#ifndef TOWN_PLAYER_EFFECT_H
#define TOWN_PLAYER_EFFECT_H
struct SpriteFrameState;

#include "town/player/record.h"
/* Prototypes of the functions defined in src/town/player/effect/ (one true prototype each; maintained by tools/headers). */

#include "common.h"
#include "shared/entity.h"
#include "shared/town_object.h"
#include "shared/vector.h"



/* create_colored_scaled_effect.c */
void create_colored_scaled_effect(IntVector3 *position);

/* effect.c */
#include "town/player/effect/random_spawns.h"

/* fade_and_grow_effect.c */
void fade_and_grow_effect(TownObjectRecord *record, s32 unused, struct SpriteFrameState *effect);

/* initialize_effect_and_adjust_value_g01140.c */
void initialize_effect_and_adjust_value(struct TownPlayerRecord *object, ObjectPosition *record, struct SpriteFrameState *sprite);
s32 compute_height_based_offset(ObjectPosition *state);
extern void D_800A5638(TownPlayerRecord *, ObjectPosition *, struct SpriteFrameState *);
extern void D_800A5A98(TownPlayerRecord *, ObjectPosition *);
void update_object_view_transition(struct TownPlayerRecord *state_arg, ObjectPosition *object);
void update_actor_effect_transition(struct TownPlayerRecord *state, ObjectPosition *actor, struct SpriteFrameState *sprite);
void update_town_movement_and_actions(TownPlayerRecord *state, ObjectPosition *table, struct SpriteFrameState *sprite);

#include "shared/sprite_frame_state.h"
void turn_entity_toward_target(struct TownPlayerRecord *entity, struct ObjectPosition *transform, SpriteFrameState *sprite);

void update_effect_record_and_dispatch(TownPlayerRecord *handler, ObjectPosition *record, struct SpriteFrameState *sprite);

typedef struct RadialSpreadPair {
    IntVector3 first;
    IntVector3 second;
} RadialSpreadPair;

extern RadialSpreadPair radial_spawn_spread_extents;
extern RadialSpreadPair paired_radial_effect_spreads;

#endif
