#ifndef TOWN_PLAYER_PERIODIC_ACTION_EFFECT_G00533_H
#define TOWN_PLAYER_PERIODIC_ACTION_EFFECT_G00533_H
struct TownPlayerRecord;
/* shared declarations for periodic action effect. */
/* Original-file evidence: inferred (adjacency/recipe/locality), inferred-strong - CL:town/func_8009408C. */

#include "common.h"
#include "shared/position_query.h"
#include "town/scene/collision.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "shared/town_object.h"
#include "shared/town_handler.h"
#include "shared/sprite_frame_state.h"
#include "town/player/coordinates.h"

typedef struct S_800917EC_2 {
    u8 pad_00[0x4];
    s32 unk_04;
    s32 unk_08;
} S_800917EC_2;

#include "town/player/action_initializers.h"
void initialize_action_object(struct TownPlayerRecord *record, struct ObjectPosition *ptr, void *ptr2);
#include "town/player.h"
void resolve_collision_axis_order(ObjectPosition *position);
void spawn_radial_effect_objects();
extern u8 periodic_radial_effect_spread[];
extern s32 periodic_effect_position;
extern u8 periodic_action_direction_frames;

/* Functions defined in this translation unit. */
void update_actor_with_periodic_effect(struct TownPlayerRecord *actor, ObjectPosition *position, s32 context);
void reset_action_handler_on_flag(struct TownPlayerRecord *handler_slot, ObjectPosition *context, SpriteFlagsView *state);

#endif
