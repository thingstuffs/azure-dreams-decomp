#ifndef DUNGEON_RESOURCE12_SLOT0_H
#define DUNGEON_RESOURCE12_SLOT0_H
#include "engine/scene/command_words.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "engine/node.h"
#include "dungeon/system/get_tile_chebyshev_distance_api.h"
#include "shared/dungeon_image_buffer.h"
#include "engine/entity/effect_slots.h"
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
#include "shared/sprite_frame_state.h"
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
#include "dungeon/system/random.h"
#include "shared/dungeon_height_query.h"
#include "dungeon/item/get_actor_height_difference_api.h"
struct ObjectPosition;

/* The size of the web, ArachneGridFrame.points. */
enum ArachneWebGeometry {
    ARACHNE_WEB_COLUMNS = 8, /* Each ring of Arachne's web has eight equally spaced points */
    ARACHNE_WEB_ROWS = 8, /* Arachne's web has eight rows of eight points each */
};

typedef struct ArachneGridFrame {
    VertexTransformRequest transform;
    s32 pad_1C;
    SVECTOR points[ARACHNE_WEB_ROWS][ARACHNE_WEB_COLUMNS];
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
    s16 ticks_left;
    s16 total_ticks; /* Initial value of ticks_left. Neither update nor draw reads this copy. */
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
    s16 angular_progress;
} WireframeSphereBody;

#include "dungeon/actor/lifecycle.h"
#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/actor/motion.h"
#include "dungeon/player/object/action_state.h"
struct ObjectNodeHeader;
struct ObjectNodeHeader;

#include "engine/scene.h"
#include "engine/cd.h"
#include "dungeon/effect/particle.h"
#include "dungeon/level/unlink_entity_node_api.h"

#include "sdk/libgte.h"
#include "engine/graphics.h"
#include "dungeon/item.h"
#include "dungeon/actor/state/create_status_linked_render_effect_api.h"
extern u8 arachne_direction_frames[];
extern u8 arachne_sleep_direction_frames[];
extern ActorActionHandler arachne_callbacks[];
extern u8 arachne_hurt_direction_frames[];
extern u8 arachne_shoot_direction_frames[];
extern u8 arachne_reset_frames[];
extern u8 arachne_move_direction_frames[];
extern u8 arachne_hop_start_direction_frames[];
extern u8 arachne_hop_direction_frames[];
extern u8 arachne_landing_direction_frames[];
extern u8 arachne_wake_and_fade_direction_frames[];
extern s16 arachne_sprite_vertex_y_offset;
extern struct SpritePartCommand *arachne_transition_sprite_source[];
extern CdReadCommand arachne_image_commands;
extern s32 arachne_transition_effect_offsets[];
extern u8 arachne_image_load_done[];
extern u8 arachne_cue_seek_done[];
struct ActorRecord *spawn_arachne(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
void update_arachne_motion_and_facing(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *sprite);
#include "dungeon/monster/turn_dispatch.h"
void advance_actor_path_script_step(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                    ActorRecord *actor);
void begin_arachne_hop_to_tile(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                               ActorRecord *actor);
s16 try_arachne_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void begin_arachne_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
s16 resolve_arachne_turn_choice(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, s32 force_move);
void walk_arachne_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_arachne_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor);
void update_pushed_arachne(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_arachne_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_arachne_spell_cast(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor);
void update_arachne_recoil(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_arachne_defeat(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_arachne_recall(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_arachne_removal(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_arachne_arrival(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_sleeping_arachne(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void wait_arachne_mp_recovery(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor);
void update_carried_arachne(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_thrown_arachne(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void settle_arachne_on_free_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                 ActorRecord *actor);
void update_arachne_random_warp(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor);
void update_arachne_fade_in(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void dim_effect_after_delay(ArachneActionEffectBody *effect);
s32 build_linked_curved_wireframe_grid(ArachneActionEffectBody *body, ObjectPosition *position,
                                       SpriteFrameState *unused_sprite);
s32 project_arachne_sprite_chain(MonsterTintTransition *initial_payload, struct ObjectPosition *position,
                                 struct SpriteFrameState *sprite);
void transform_and_queue_line_packets(ArachneLineSegmentBody *endpoints, ObjectPosition *position,
                                      SpriteFrameState *sprite, s16 depth_bias);
s32 queue_line_packets_for_node_chain(ArachneLineSegmentBody *body, ObjectPosition *position, SpriteFrameState *sprite);
void count_down_lifetime_and_flag_removal(ArachneLineSegmentBody *segment);
void build_animated_spherical_wireframe(WireframeSphereBody *effect, ObjectPosition *origin, SpriteFrameState *sprite);
void create_wireframe_sphere_effect(ActorRecord *source, struct ObjectPosition *spawn_pos,
                                    struct SpriteFrameState *unused_sprite);
void wait_to_begin_arachne_replacement(ActorRecord *body, ObjectPosition *unused_position,
                                       SpriteFrameState *unused_sprite, ActorRecord *actor);
void update_arachne_overlay_then_restore_tint(MonsterTintTransition *entity, ObjectPosition *unused_position,
                                              SpriteFrameState *sprite);
void update_arachne_replacement(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor);
void update_arachne_floor_trap(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor);
void finish_arachne_fall(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

#endif
