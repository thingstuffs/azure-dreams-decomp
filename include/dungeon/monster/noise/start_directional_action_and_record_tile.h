#ifndef DUNGEON_OVL_7F43F800_P08_H
#define DUNGEON_OVL_7F43F800_P08_H
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "records/Rec_func_800A9E70_arg0.h"
#include "records/Rec_func_800AA258_arg2.h"

#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor/status.h"
#include "engine/node.h"
#include "engine/node/allocation.h"
#include "dungeon/player/object.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"
#include "dungeon/system.h"
#include "engine/graphics.h"
#include "sdk/libgte.h"
#include "dungeon/effect/depth_projection_work.h"

/* Lifetime, direction, and anchor fields for the timed Noise visual node. */
typedef struct TimedActorVisualEffectBody {
    u8 pad_00[0x94];
    s16 direction;
    s16 ticks_remaining;
    u8 pad_98[0x6];
    s16 secondary_ticks;
    u8 pad_A0[0x2];
    s16 use_linked_position;
    u8 pad_A4[0x4];
    ObjectPosition *reference_position;
} TimedActorVisualEffectBody;

extern void select_sprite_entry(void *object, s16 table_index, s16 entry_index);

extern void *find_eligible_actor_at_tile_and_height(ActorRecord *actor, s32 x, s32 y_in, s16 value);


u32 try_apply_magic_bind_scaled(ActorRecord *record, ActorRecord *target);
#include "modules/dungeon_ovl_7f43f800_p01.h"
#include "dungeon/monster/noise_frames.h"
extern u8 noise_frame_set_2[];
void start_directional_action_and_record_tile(ActorRecord *action_state, ObjectPosition *action_context, SpriteFrameState *sprite, ActorRecord *actor);
void advance_noise_sprite_copy_action(ActorRecord *effect_state, ObjectPosition *position, SpriteFrameState *source_mesh, ActorRecord *actor);
void update_noise_behavior(ActorRecord *motion, ObjectPosition *render_ctx, SpriteFrameState *map_entity, ActorRecord *actor);
void update_effect_visuals_and_lifetime(TimedActorVisualEffectBody *state_arg, ObjectPosition *position, SpriteFrameState *effect_arg);
#endif
