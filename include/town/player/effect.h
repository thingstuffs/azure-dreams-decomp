#ifndef TOWN_PLAYER_EFFECT_H
#define TOWN_PLAYER_EFFECT_H
struct SpriteFrameState;

#include "town/player/record.h"
/* Prototypes of the functions defined in src/town/player/effect/. */

#include "common.h"
#include "shared/entity.h"
#include "shared/town_object.h"
#include "shared/vector.h"

/* create_colored_scaled_effect.c */
void create_colored_scaled_effect(ObjectPosition *position);

#include "town/player/effect/random_spawns.h"

/* fade_and_grow_effect.c */
void fade_and_grow_effect(TownObjectRecord *object, ObjectPosition *unused_position, struct SpriteFrameState *sprite);

/* riding_controls_and_dismount.c */
void dismount_bicycle_with_jump(struct TownPlayerRecord *player, ObjectPosition *position,
                                struct SpriteFrameState *sprite);
s32 compute_height_based_offset(ObjectPosition *position);
extern void update_camera_steered_bicycle(TownPlayerRecord *, ObjectPosition *);
void update_object_view_transition(struct TownPlayerRecord *player, ObjectPosition *motion);
void level_bicycle_camera_then_switch_controls(struct TownPlayerRecord *player, ObjectPosition *position,
                                               struct SpriteFrameState *sprite);
void update_town_movement_and_actions(TownPlayerRecord *player, ObjectPosition *position,
                                      struct SpriteFrameState *sprite);

#include "shared/sprite_frame_state.h"
void turn_entity_toward_target(struct TownPlayerRecord *entity, struct ObjectPosition *position,
                               SpriteFrameState *sprite);

void update_player_on_bicycle(TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite);

typedef struct RadialSpreadPair {
    IntVector3 spread;
    IntVector3 second;
} RadialSpreadPair;

#endif
