#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/actor/spend_actor_mp_api.h"
#include "shared/object_node.h"
#ifndef DUNGEON_OVL_FA7000_H
#define DUNGEON_OVL_FA7000_H
#include "engine/node/registration.h"
struct ActorRecord;
#include "common.h"
#include "sdk/libgte_matrix.h"
#include "shared/entity.h"
#include "shared/tile_object.h"
#include "shared/sprite_frame_state.h"
#include "records/Rec_func_800A9E70_arg0.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/system.h"
#include "engine/node/allocation.h"
#include "engine/node.h"
#include "dungeon/actor/status.h"
#include "engine/graphics/select_sprite_entry_api.h"
struct ObjectNodeHeader;
struct SpriteFrameState;
extern ActorActionHandler zu_callbacks[];
extern u8 zu_default_frames[];
/* This retail bank used the signed-halfword declaration. */
void update_map_cell_flags_with_item_limit(s32 x, s32 y, u16 flags);
void cycle_map_cell_flags(s16 x, s16 y, u16 flags);
s16 get_actor_height_difference(ActorRecord *left_actor, ActorRecord *right_actor);
s32 begin_ready_actor_directional_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, u8 *direction_frames);
void *spawn_zu_actor(s16 flags, s16 kind_id, s16 variant, s16 spawn_value);
void update_zu_movement(ActorRecord *entity, ObjectPosition *motion, SpriteFrameState *sprite_arg);
void update_zu_behavior(ActorRecord *body, ObjectPosition *context, struct SpriteFrameState *sprite, ActorRecord *actor);
void advance_zu_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
s32 try_begin_zu_directional_action(ActorRecord *body, ObjectPosition *position, struct SpriteFrameState *sprite, ActorRecord *actor);
void begin_zu_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity);
s16 check_zu_action_ready(struct ActorRecord *actor, ObjectPosition *position, SpriteFrameState *secondary_context, s32 force_move);
void select_zu_tile_movement_callback(ActorRecord *body, ObjectPosition *motion, struct SpriteFrameState *source, ActorRecord *actor);
void select_zu_linked_motion_callback(ActorRecord *state, ObjectPosition *action, struct SpriteFrameState *source, ActorRecord *target);
void update_zu_windup_strike(ActorRecord *body, ObjectPosition *motion,struct SpriteFrameState *sprite, ActorRecord *actor);
void update_zu_spell_action(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *actor_input, ActorRecord *actor);
void restore_zu_to_tile(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity);
void update_zu_defeat_removal(ActorRecord *body, ObjectPosition *motion_data, SpriteFrameState *sprite_data, ActorRecord *actor);
void update_zu_hop_and_shrink(ActorRecord *body, ObjectPosition *position, SpriteFrameState *source, ActorRecord *actor);
void forward_actor_removal_callback(ActorRecord *body, ObjectPosition *position, SpriteFrameState *source, ActorRecord *actor);
void finish_zu_hop_and_grow(ActorRecord *body, ObjectPosition *position, struct SpriteFrameState *source, ActorRecord *actor);
void update_sleeping_zu(ActorRecord *controller, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void advance_zu_animation(ActorRecord *controller, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *entity);
void update_zu_sprite_state(ActorRecord *body, ObjectPosition *position, struct SpriteFrameState *sprite, ActorRecord *actor);
void finish_zu_thrown_travel(ActorRecord *state, ObjectPosition *action, struct SpriteFrameState *source, ActorRecord *target);
void finish_zu_terrain_move(ActorRecord *body, ObjectPosition *position, struct SpriteFrameState *source, ActorRecord *actor);
void restore_after_spinning_fall(ActorRecord *body, ObjectPosition *position, struct SpriteFrameState *source, ActorRecord *actor);
void restore_after_fade_in(ActorRecord *body, ObjectPosition *position, struct SpriteFrameState *source, ActorRecord *unused_actor);
struct BankEffectFadeBody;
void update_zu_effect_fade(struct BankEffectFadeBody *effect, ObjectPosition *position, struct SpriteFrameState *visual);
struct CylindricalEffectWork;

/* Spin, height drift, and fade phase for a bank effect particle. */
typedef struct BankEffectFadeBody {
    u8 pad_00[0x4];
    SVECTOR offset;
    SVECTOR origin;
    SVECTOR rotation;
    u8 pad_1C[0x2C];
    u16 countdown;
    u8 pad_4A[0x2];
    s16 phase;
} BankEffectFadeBody;

void begin_zu_action_with_message(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *part_b, ActorRecord *actor);
void update_zu_timed_effect(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *animation_input, ActorRecord *actor);
void create_cylindrical_effect(struct CylindricalEffectWork *actor);
extern const u8 zu_action_message_suffix[20];

void *create_flagged_dungeon_object(s16 flags, s16 kind_id, s16 variant, s16 spawn_value);
void *create_masked_effect_node(s16 flags, s16 kind_id, s16 variant, s16 spawn_value);
void *spawn_zu_slot_d(s16 flags, s16 kind_id, s16 variant, s16 spawn_value);

struct ObjectPosition;

/* Linked copy of update_zu_behavior. */
void func_8016B138(struct ActorRecord *, struct ObjectPosition *, struct SpriteFrameState *, struct ActorRecord *);

#endif

/* Functions and data declared for other files. */
void *create_actor_kind_object(s16 flags, s16 field24_input, s16 field25_input, s16 field0A_input);
void *create_configured_overlay_actor_third(s16 flags, s16 kind_id, s16 variant, s16 spawn_value);
void *spawn_zu_slot_f(s16 spawn_flags, s16 attr_a, s16 attr_b, s16 attr_c);
