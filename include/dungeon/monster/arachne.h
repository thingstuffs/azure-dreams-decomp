#ifndef DUNGEON_RESOURCE12_SLOT0_H
#define DUNGEON_RESOURCE12_SLOT0_H
struct ActorRecord;

#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/actor/spend_actor_mp_api.h"
#include "dungeon/effect/particle/vertex_transform.h"
#include "shared/vec3s.h"
#include "dungeon/monster/action_entries.h"
#include "shared/dungeon_effect_status.h"
#include "shared/sound_state.h"
#include "dungeon/globals.h"
#include "engine/node/registration.h"
struct SpriteFrameState;
struct ObjectPosition;
#include "common.h"
#include "sdk/libgte.h"
#include "dungeon/effect/particle/vertex_transform.h"
#include "dungeon/actor.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "records/Rec_D_80082E80.h"
#include "shared/sprite_frame_state.h"
#include "records/Rec_func_800A9E70_arg0.h"
#include "shared/def_table.h"
#include "shared/object_flags.h"
#include "shared/gpu_packets.h"
#include "sdk/libc.h"
#include "sdk/libgpu.h"
#include "dungeon/system.h"
#include "dungeon/player/object.h"
#include "engine/texture.h"
#include "engine/node/allocation.h"
#include "dungeon/actor/status.h"
#include "sdk/abs.h"
struct ObjectPosition;












typedef struct ArachneGridFrame {
    VertexTransformRequest transform;
    s32 pad_1C;
    SVECTOR points[8][8];
} ArachneGridFrame;
typedef struct {
    u32 tag;
    u32 color0;
    u32 xy0;
    u32 color1;
    u32 xy1;
} ProjectedLineG2;
typedef struct ArachneActionEffectBody {
    SVECTOR origin;
    s32 color;
    s16 dim_phase;
    s16 expand_ticks_left;
    u16 facing;
    s16 ground_delta;
} ArachneActionEffectBody;
typedef Vec3s ArachneVertex;

/* The creator sets the line segment endpoints and the two countdown halfwords.
 * The node update counts the first halfword down and the draw callback reads both endpoints. */
typedef struct ArachneLineSegmentBody {
    /* PAD: Bytes 0x00-0x19, 0x1E-0x63 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x1A];
    u16 ticks;
    s16 total_ticks; /* the creator's copy of ticks; not read */
    u8 pad_1E[0x46];
    ArachneVertex first;
    ArachneVertex second;
} ArachneLineSegmentBody;

/* The sphere creator initializes the countdown and opening angle before installing the wireframe update. */
typedef struct WireframeSphereBody {
    u8 pad_00[6];
    s16 phase;
    s16 ticks_remaining;
    s16 source_timer;
    u16 angular_progress;
} WireframeSphereBody;

s32 Control_CD();
s32 generate_random_value(void);
void initialize_actor_sprite_and_animation(struct ObjectNodeHeader *node, struct ObjectPosition *position, struct SpriteFrameState *sprite, s32 init_flags);
#include "dungeon/actor/lifecycle.h"
#include "dungeon/item/find_active_rect_containing_point_api.h"
s32 begin_ready_actor_directional_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, u8 *direction_frames);
#include "dungeon/actor/motion.h"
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

s32 resolve_record_orientation_or_fallback();
#include "engine/cd.h"
#include "dungeon/effect/particle.h"
#include "dungeon/level/unlink_entity_node_api.h"

s32 get_entity_effect_value(ActorRecord *actor, s32 effect_id);
s32 func_80042900(ActorRecord *entry, s32 effect_id);
s32 get_tile_chebyshev_distance(void *, void *);

s32 interpolate_actor_to_terrain_tile(ActorRecord *, ObjectPosition *, SpriteFrameState *, ActorRecord *);
void func_80065770();
s32 ratan2(s32, s32);
void unlink_node(ObjectNodeHeader *);
#include "engine/graphics.h"
s32 lookup_masked_byte_table(ActorRecord *actor);
#include "dungeon/item.h"
#include "dungeon/actor/state/create_status_linked_render_effect_api.h"
extern u8 arachne_direction_frames[];
extern u8 arachne_alt_direction_frames[];
extern ActorActionHandler arachne_callbacks[];
extern u8 arachne_hurt_direction_frames[];
extern u8 arachne_frame_set[];
extern u8 arachne_reset_frames[];
extern u8 arachne_move_direction_frames[];
extern u8 arachne_hop_start_direction_frames[];
extern u8 arachne_hop_direction_frames[];
extern u8 arachne_landing_direction_frames[];
extern u8 arachne_wake_and_fade_direction_frames[];
extern s16 arachne_sprite_vertex_y_offset;
extern void *arachne_transition_sprite_source[];
extern u8 dungeon_resource_buffer[];
extern u32 arachne_image_commands[];
extern s32 arachne_transition_effect_offsets[];
extern u8 arachne_image_load_done[];
extern u8 arachne_effect_load_done[];
void *spawn_arachne_slot_g(s16 spawn_flags, s16 attr_a, s16 attr_b, s16 attr_c);
void update_arachne_motion_and_facing(ActorRecord *entity, ObjectPosition *motion, SpriteFrameState *part);
void update_arachne_turn_action(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void advance_actor_path_script_step(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void begin_arachne_directional_animation(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *display, ActorRecord *actor);
s32 try_arachne_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void begin_arachne_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
s32 relink_arachne_path(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, s32 force_state_arg);
void finish_arachne_tile_move(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void complete_arachne_arc_movement(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void finish_arachne_linked_motion(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void advance_arachne_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void advance_actor_motion_and_wait(ActorRecord *body, ObjectPosition *transform, SpriteFrameState *sprite, ActorRecord *actor);
void update_arachne_recoil(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void advance_entity_fade_effect(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void advance_arachne_hop_and_shrink(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void advance_arachne_removal(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void finish_arachne_hop_and_grow(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void advance_arachne_status_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *in_actor);
void resume_arachne_after_status_animation(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *entity);
void update_arachne_parent_motion(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void finish_arachne_thrown_travel(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void finish_arachne_terrain_move(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void finish_arachne_spinning_fall(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void finish_arachne_fade_in(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void dim_effect_after_delay(ArachneActionEffectBody *effect);
s32 build_linked_curved_wireframe_grid(ArachneActionEffectBody *body, ObjectPosition *position, SpriteFrameState *unused_sprite);
s32 project_arachne_sprite_chain(MonsterTintTransition *initial_payload, ObjectPosition *position, SpriteFrameState *sprite, s32 unused);
void transform_and_queue_line_packets(ArachneLineSegmentBody *endpoints, ObjectPosition *position, SpriteFrameState *sprite, s16 depth_bias);
s32 queue_line_packets_for_node_chain(ArachneLineSegmentBody *initial_state, ObjectPosition *position, SpriteFrameState *sprite);
void count_down_lifetime_and_flag_removal(ArachneLineSegmentBody *segment);
void build_animated_spherical_wireframe(WireframeSphereBody *effect, ObjectPosition *origin, SpriteFrameState *sprite);
void create_wireframe_sphere_effect(void *source_arg, ObjectPosition *spawn_pos, struct SpriteFrameState *unused_sprite);
void wait_for_arachne_activity(ActorRecord *entity_data, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *actor);
void fade_effect_to_neutral(MonsterTintTransition *entity, ObjectPosition *unused_position, SpriteFrameState *sprite);
void advance_effect_sequence_and_restore_actor(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void finish_arachne_floor_trap(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void finish_arachne_action_flag(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void *spawn_arachne(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);

void D_80164A44(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite);
void D_80164E70(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
enum ArachneState {
    ARACHNE_STATE_REPLACEMENT = 0x17, /* replaced by another monster */
};

#endif
