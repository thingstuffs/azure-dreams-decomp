#ifndef DUNGEON_RESOURCE10_SLOT0_H
#define DUNGEON_RESOURCE10_SLOT0_H

#include "engine/scene/command_words.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/actor/spend_actor_mp_api.h"
#include "shared/dungeon_effect_status.h"
#include "shared/sound_state.h"
#include "dungeon/globals.h"
#include "engine/node/registration.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/system/get_tile_chebyshev_distance_api.h"
#include "shared/dungeon_image_buffer.h"
#include "engine/entity/effect_slots.h"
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
#include "shared/entity.h"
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
#include "dungeon/system/random.h"
#include "shared/dungeon_height_query.h"
#include "dungeon/item/get_actor_height_difference_api.h"

struct SpriteFrameState;
struct ObjectPosition;

/* The converging sprite retains the origin and integrates its own velocity and acceleration. */
typedef struct SnowmanConvergingSpriteBody {
    SpriteColor base_color;
    u8 pad_04[4];
    s32 initial_color;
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

typedef EffectDirectionOffsets SnowmanDirectionTable;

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

#include "engine/cd/cd_command_queue.h"
extern const SnowmanDirectionTable snowman_attack_direction_offsets;
extern const SnowmanDirectionTable oscillating_effect_directions;
struct ActorRecord;
#include "dungeon/actor/lifecycle.h"
#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/player/object/action_state.h"
struct ObjectNodeHeader;
struct ObjectNodeHeader;

#include "engine/cd.h"

#include "engine/graphics.h"
#include "dungeon/level/unlink_entity_node_api.h"
#include "dungeon/item.h"
#include "dungeon/actor/state/create_status_linked_render_effect_api.h"
#include "dungeon/effect/sprite/shared_entries.h"
#include "engine/node.h"
extern u8 snowman_direction_frames[];
extern u8 snowman_sleep_direction_frames[];
extern u8 snowman_hop_start_direction_frames[];
extern u8 snowman_idle_hop_direction_frames[];
extern u8 snowman_landing_direction_frames[];
extern ActorActionHandler snowman_callbacks[];
extern u8 snowman_hurt_direction_frames[];
extern u8 snowman_spell_direction_frames[];
extern u8 snowman_inactive_direction_frames[];
extern u8 snowman_move_direction_frames[];
extern u8 snowman_hop_direction_frames[];
extern u8 snowman_attack_frames[];
extern u8 snowman_defeat_direction_frames[];
extern u8 snowman_wake_direction_frames[];
extern u8 snowman_break_obstacles_direction_frames[];
extern s16 snowman_sprite_vertex_y_offset;
extern SpritePartTexture snowman_particle_sprite_source;
extern struct SpritePartCommand *snowman_transition_sprite_source[];
extern CdReadCommand snowman_image_commands;
extern s32 snowman_cd_effect_resource_offsets[];
extern u8 snowman_image_load_done[];
extern u8 snowman_cue_seek_done[];
struct PointRecord;
s32 draw_snowman_point_chain(struct PointRecord *point, struct ObjectPosition *position,
                             struct SpriteFrameState *unused_sprite);
void move_and_shrink_fading_effect(SnowmanConvergingSpriteBody *effect, ObjectPosition *position,
                                   struct SpriteFrameState *sprite);
void create_converging_fading_sprite(
    ObjectNodeHeader *origin, s16 effect_id, s32 color, s16 duration,
    s16 offset_x, s16 offset_y, s16 offset_z);
struct ActorRecord *spawn_snowman(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
void update_snowman_motion_and_facing(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite);
void update_snowman_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void advance_snowman_stored_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                 ActorRecord *actor);
void choose_snowman_move(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void begin_snowman_hop_to_tile(ActorRecord *body, struct ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor);
s16 try_snowman_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void begin_snowman_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
s16 resolve_snowman_turn_choice(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, s32 force_move);
void walk_snowman_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_snowman_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor);
void update_pushed_snowman(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_snowman_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_snowman_spell_cast(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor);
void update_monster_knock_back_recoil(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                      ActorRecord *actor);
void remove_defeated_snowman(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_snowman_recall(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_snowman_removal(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_snowman_arrival(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_sleeping_snowman(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void wait_snowman_mp_recovery(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor);
void update_carried_snowman(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_thrown_snowman(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void settle_snowman_on_free_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                 ActorRecord *actor);
void update_snowman_random_warp(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor);
void update_snowman_fade_in(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void resolve_snowman_attack_at_tile(ActorRecord *actor, s32 target_x, s32 target_y, s32 target_height);
void prepare_directional_attacks_for_neighbor_entities(ActorRecord *cursor, s32 tile_x, s32 tile_y, s16 target_height);
void begin_snowman_break_obstacles(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                   ActorRecord *actor);
void update_snowman_break_obstacles(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                    ActorRecord *actor);
s32 project_snowman_sprite_chain(MonsterTintTransition *initial_payload, struct ObjectPosition *position,
                                 struct SpriteFrameState *sprite);
void update_effect_motion_and_brightness(RandomizedOscillatingEffectBody *effect, ObjectPosition *position,
                                         SpriteFrameState *sprite);
void spawn_randomized_oscillating_effect(ActorRecord *body, ObjectPosition *origin, SpriteFrameState *sprite,
                                         ActorRecord *actor);
void wait_to_begin_snowman_replacement(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                       ActorRecord *actor);
void restore_snowman_scene_tint(MonsterTintTransition *task, struct ObjectPosition *position,
                                struct SpriteFrameState *sprite);
void update_snowman_replacement(struct ActorRecord *body, struct ObjectPosition *position,
                                struct SpriteFrameState *sprite, struct ActorRecord *actor);
void update_snowman_floor_trap(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor);
void propagate_snowman_action_flag(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                   ActorRecord *actor);

/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
enum SnowmanState {
    SNOWMAN_STATE_BREAK_OBSTACLES = 0x17, /* strong attack on the tile ahead, also breaks walls and rocks */
    SNOWMAN_STATE_REPLACEMENT = 0x18, /* replaced by another monster */
};

#endif
