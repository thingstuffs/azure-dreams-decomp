#ifndef DUNGEON_RESOURCE10_SLOT0_H
#define DUNGEON_RESOURCE10_SLOT0_H

#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/actor/spend_actor_mp_api.h"
#include "shared/dungeon_effect_status.h"
#include "shared/sound_state.h"
#include "dungeon/globals.h"
#include "engine/node/registration.h"
struct ObjectPosition;
#include "shared/gpu_packets.h"
#include "dungeon/actor.h"
#include "common.h"
#include "dungeon/monster/direction_offset.h"
#include "shared/sprite_part_command.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/dir_step.h"
#include "shared/dungeon_status.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "records/Rec_func_800A9E70_arg0.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "shared/sprite_frame_state.h"
#include "shared/def_table.h"
#include "sdk/libc.h"
#include "sdk/libgpu.h"
#include "dungeon/actor/animation.h"
#include "dungeon/actor/motion.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "engine/texture.h"
#include "dungeon/actor/status.h"
#include "engine/node/allocation.h"
#include "dungeon/actor/state.h"
#include "sdk/libgte.h"

struct SpriteFrameState;
struct ObjectPosition;


/* The converging sprite retains the origin and integrates its own velocity and acceleration. */
typedef struct SnowmanConvergingSpriteBody {
    SpriteColor base_color;
    u8 pad_04[4];
    s32 initial_value;
    u8 pad_0C[8];
    s16 effect_id;
    u8 pad_16[0x1C];
    s16 remaining;
    s16 duration;
    s16 target_x;
    s16 target_y;
    s16 target_z;
    u8 pad_3C[4];
    s32 velocity_x;
    s32 velocity_y;
    s32 velocity_z;
    s32 acceleration_x;
    s32 acceleration_y;
    s32 acceleration_z;
} SnowmanConvergingSpriteBody;

typedef DirectionOffsetTable SnowmanDirectionTable;

/* Motion, phase, sprite source, and radial extent for oscillating particles. */
typedef struct RandomizedOscillatingEffectBody {
    /* PAD: Bytes 0x00-0x17, 0x1C-0x27, 0x34-0x61 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x18];
    s16 heading;
    s16 age;
    u8 pad_1C[0xC];
    SpritePartTexture sprite_source;
    u8 pad_34[0x2E];
    s16 swing_radius;
} RandomizedOscillatingEffectBody;


extern s32 Control_CD();
extern const SnowmanDirectionTable snowman_attack_direction_offsets;
extern const SnowmanDirectionTable oscillating_effect_directions;
s32 generate_random_value(); /* Callers pass zero or one argument. The function replaces the argument value before reading it. */
struct ActorRecord;
#include "dungeon/actor/lifecycle.h"
#include "dungeon/item/find_active_rect_containing_point_api.h"
s32 begin_ready_actor_directional_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, u8 *direction_frames);
void cycle_map_cell_flags(s16 x, s16 y, u16 flags);
void update_map_cell_flags_with_item_limit(s32 x, s32 y, u16 flags);
s32 check_movement_clearance_and_height(u32, void *, void *, s16);
s32 update_actor_proximity_flag(struct SpriteFrameState *sprite, ActorRecord *actor, s32 lower_limit, s32 upper_limit, s8 *result);
s16 get_actor_height_difference(ActorRecord *left_actor, ActorRecord *right_actor);
s16 check_diagonal_side_height(s32 direction, s16 tile_x, s16 tile_y, s16 height);
ActorRecord *prepare_directional_attack(ActorRecord *actor, SpriteFrameState *sprite, u32 facing, s32 distance, ActorRecord *target);
s16 check_entity_interaction_compatibility(ActorRecord *, ActorRecord *);
#include "dungeon/player/object/action_state.h"
struct ObjectNodeHeader;
struct ObjectNodeHeader;

#include "engine/cd.h"

s32 get_entity_effect_value(ActorRecord *actor, s32 effect_id);
s32 func_80042900(ActorRecord *entry, s32 effect_id);
s32 get_tile_chebyshev_distance(void *, void *);

s32 interpolate_actor_to_terrain_tile(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
#include "engine/graphics.h"
s32 lookup_masked_byte_table(ActorRecord *actor);
#include "dungeon/level/unlink_entity_node_api.h"
#include "dungeon/item.h"
#include "dungeon/actor/state/create_status_linked_render_effect_api.h"
#include "dungeon/effect/sprite/shared_entries.h"
#include "engine/node.h"
extern u8 snowman_direction_frames[];
extern u8 snowman_alt_direction_frames[];
extern u8 snowman_frame_set_2[];
extern u8 snowman_frame_set[];
extern u8 snowman_frame_set_3[];
extern ActorActionHandler snowman_callbacks[];
extern u8 snowman_hurt_direction_frames[];
extern u8 snowman_spell_direction_frames[];
extern u8 snowman_inactive_direction_frames[];
extern u8 snowman_move_direction_frames[];
extern u8 snowman_hop_direction_frames[];
extern u8 snowman_attack_frames[];
extern u8 snowman_defeat_direction_frames[];
extern u8 snowman_frame_set_1[];
extern u8 snowman_attack_direction_frames[];
extern s16 snowman_sprite_vertex_y_offset;
extern SpritePartTexture snowman_particle_sprite_source;
extern void *snowman_transition_sprite_source[];
extern u8 dungeon_resource_buffer[];
extern u32 snowman_image_commands[];
extern s32 snowman_cd_effect_resource_offsets[];
extern u8 snowman_image_load_done[];
extern u8 snowman_effect_load_done[];
struct PointRecord;
s32 draw_snowman_point_chain(struct PointRecord *item_data, struct ObjectPosition *coords);
void move_and_shrink_fading_effect(SnowmanConvergingSpriteBody *effect, ObjectPosition *position, struct SpriteFrameState *sprite);
void create_converging_fading_sprite(
    ObjectNodeHeader *origin, s16 effect_id, s32 effect_value, s16 duration,
    s16 offset_x, s16 offset_y, s16 offset_z);
void *spawn_snowman(s16 flags, s16 kind_id, s16 variant, s32 spawn_value);
void update_actor_callbacks_animation_and_ground(ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite);
void update_snowman_behavior(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void advance_snowman_stored_path(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *state);
void choose_snowman_move(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor_data);
void begin_snowman_step_animation(ActorRecord *actor_state, struct ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
s32 try_snowman_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void begin_snowman_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
s16 relink_snowman_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, s32 force_state_arg);
void move_snowman_to_tile(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void hop_snowman_to_tile(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void update_snowman_linked_motion(ActorRecord *state, ObjectPosition *entity, SpriteFrameState *position, ActorRecord *graphic);
void advance_timed_attack_animation_and_damage(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void advance_snowman_spell_action(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void advance_snowman_hit_recoil(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void remove_defeated_snowman(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void shrink_hopping_snowman(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void advance_snowman_removal(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void grow_hopping_snowman(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void advance_snowman_status_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void advance_snowman_mp_action(ActorRecord *body, ObjectPosition *actor_index, SpriteFrameState *sprite, ActorRecord *entity_in);
void update_snowman_parent_motion(ActorRecord *body, ObjectPosition *action, SpriteFrameState *entity, ActorRecord *map_object);
void update_thrown_snowman(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void settle_snowman_on_tile(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void resume_snowman_after_spinning_fall(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void fade_in_snowman(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void resolve_snowman_attack_at_tile(ActorRecord *actor, s32 target_x, s32 target_y, s32 target_height);
void prepare_directional_attacks_for_neighbor_entities(ActorRecord *cursor, s32 tile_x, s32 tile_y, s16 target_height);
void begin_snowman_action_and_spend_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *anim_state, ActorRecord *actor);
void advance_directional_attack_sequence(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity);
s32 project_snowman_sprite_chain(MonsterTintTransition *initial_payload, ObjectPosition *position, SpriteFrameState *sprite, s32 unused);
void update_effect_motion_and_brightness(RandomizedOscillatingEffectBody *effect, ObjectPosition *motion, SpriteFrameState *sprite);
void spawn_randomized_oscillating_effect(ActorRecord *body, ObjectPosition *origin, SpriteFrameState *sprite, ActorRecord *actor);
void wait_for_snowman_action_slot(ActorRecord *entity_data, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void restore_snowman_scene_tint(MonsterTintTransition *task, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void advance_snowman_cd_image_sequence(struct ActorRecord *body, struct ObjectPosition *position, struct SpriteFrameState *sprite, struct ActorRecord *actor);
void resolve_snowman_floor_trap(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void propagate_snowman_action_flag(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);

/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
enum SnowmanState {
    SNOWMAN_STATE_DIRECTIONAL_ATTACK = 0x17, /* special attack in the facing direction */
    SNOWMAN_STATE_REPLACEMENT = 0x18, /* replaced by another monster */
};

#endif
