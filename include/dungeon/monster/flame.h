#ifndef DUNGEON_RESOURCE06_SLOT0_H
#define DUNGEON_RESOURCE06_SLOT0_H

#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/actor/spend_actor_mp_api.h"
#include "shared/dungeon_effect_status.h"
#include "dungeon/monster/action_entries.h"
#include "shared/sound_state.h"
#include "dungeon/globals.h"
#include "engine/node/registration.h"
struct ObjectPosition;
struct SpriteFrameState;
#include "common.h"
#include "shared/vector.h"
#include "dungeon/actor.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dungeon_effect_views.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/dir_step.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/flame/strip_piece.h"
#include "records/Rec_func_800A9E70_arg0.h"
#include "records/Rec_D_80082E80.h"
#include "shared/def_table.h"
#include "shared/object_flags.h"
#include "shared/gpu_packets.h"
#include "sdk/libc.h"
#include "sdk/libgpu.h"
#include "dungeon/actor/animation.h"
#include "dungeon/actor/motion.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/effect/projected_quad_scratch.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "dungeon/actor/status.h"
#include "engine/node/allocation.h"
#include "sdk/abs.h"
#include "sdk/libgte.h"
struct S_800AD594_0;
struct SpriteFrameState;
struct ObjectPosition;













typedef struct R06_80174334_S_80174334_5 {
    u32 unk_00;
    /* UNION: project_and_queue_textured_quad reserves a packet at packetCursor, copies the first color word
     * and sets its command byte. */
    union { struct { u32 v; } at00; struct { u8 pad[0x3]; u8 v; } at03; } unk_04;   
    /* UNION: project_and_queue_textured_quad reserves the packet at packetCursor. RotAverage4 fills xy0.word
     * and the bounds test reads both halves of that word. */
    union {
        s32 word;
        struct { s16 x; s16 y; } parts;
    } xy0;
    u16 unk_0C;
    u16 unk_0E;
    u32 unk_10;
    /* UNION: project_and_queue_textured_quad reserves the packet at packetCursor. RotAverage4 fills xy1.word
     * and the bounds test reads both halves of that word. */
    ScratchPair xy1;
    /* UNION: project_and_queue_textured_quad writes the +0x18 UV pair on the packet reserved at packetCursor
     * and decrements U by byte for reversed edges. */
    union { u16 u16; u8 u8; } unk_18;   
    u16 unk_1A;
    u32 unk_1C;
    /* UNION: project_and_queue_textured_quad reserves the packet at packetCursor. RotAverage4 fills xy2.word
     * and the bounds test reads both halves of that word. */
    ScratchPair xy2;
    /* UNION: project_and_queue_textured_quad writes the +0x24 UV pair on the packet reserved at packetCursor
     * and decrements V by byte for reversed edges. */
    union { struct { u16 v; } at00; struct { u8 pad[0x1]; u8 v; } at01; } unk_24;   
    u8 pad_26[0x2];
    u32 unk_28;
    /* UNION: project_and_queue_textured_quad reserves the packet at packetCursor. RotAverage4 fills xy3.word
     * and the bounds test reads both halves of that word. */
    union {
        s32 word;
        struct { s16 x; s16 y; } parts;
    } xy3;
    /* UNION: project_and_queue_textured_quad writes the +0x30 UV pair on the packet reserved at packetCursor
     * and decrements U and V by byte for reversed edges. */
    union {
        struct { u16 v; } at00;
        struct { u8 v; } at00u;
        struct { u8 pad[0x1]; u8 v; } at01;
    } unk_30;   
} R06_80174334_S_80174334_5;

/* One ring segment owns its tint, fade timer and the four corners copied to the strips. */
typedef struct FlameRingSegment {
    u8 pad_00[4];
    u8 red;
    u8 green;
    u8 blue;
    u8 pad_07[0xF];
    s16 phase;
    u8 pad_18[2];
    s16 remaining_ticks;
    u16 source_action_timer;
    s16 texture_offset;
    u16 texture_tick;
    u8 pad_22[0x42];
    s16 vertices[4][3];
} FlameRingSegment;


extern s32 Control_CD();
s32 generate_random_value(void);
s32 select_sprite_entry();
struct ActorRecord;
#include "dungeon/actor/lifecycle.h"
#include "dungeon/item/find_active_rect_containing_point_api.h"
s32 begin_ready_actor_directional_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, u8 *direction_frames);
void cycle_map_cell_flags(s16 x, s16 y, u16 flags);
void update_map_cell_flags_with_item_limit(s32 x, s32 y, u16 flags);
s32 update_actor_proximity_flag(struct SpriteFrameState *sprite, ActorRecord *actor, s32 lower_limit, s32 upper_limit, s8 *result);
s16 get_actor_height_difference(ActorRecord *left_actor, ActorRecord *right_actor);
s16 check_diagonal_side_height(s32 direction, s16 tile_x, s16 tile_y, s16 height);
s32 check_directional_move_and_terrain(u32, void *, ActorRecord *, u16);
ActorRecord *prepare_directional_attack(ActorRecord *actor, SpriteFrameState *sprite, u32 facing, s32 distance, ActorRecord *target);
s16 check_entity_interaction_compatibility(ActorRecord *, ActorRecord *);
#include "dungeon/player/object/action_state.h"
struct ObjectNodeHeader;
struct ObjectNodeHeader;

#include "engine/cd.h"
#include "dungeon/level/unlink_entity_node_api.h"

s32 get_entity_effect_value(ActorRecord *actor, s32 effect_id);
s32 func_80042900(ActorRecord *entry, s32 effect_id);
s32 get_tile_chebyshev_distance(void *, void *);

s32 interpolate_actor_to_terrain_tile(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void project_sprite_commands(void *context, struct ObjectPosition *position, struct SpriteFrameState *sprite, s16 depth_bias);
void unlink_node(ObjectNodeHeader *);
s32 lookup_masked_byte_table(ActorRecord *actor);
#include "dungeon/item.h"
#include "dungeon/actor/state/create_status_linked_render_effect_api.h"
#include "dungeon/data.h"
extern u8 flame_direction_frames[];
extern u8 flame_alt_direction_frames[];
extern ActorActionHandler flame_callbacks[];
extern u8 flame_hurt_direction_frames[];
extern u8 flame_spell_direction_frames[];
extern u8 flame_frame_set_1[];
extern u8 flame_frame_set[];
extern s16 flame_sprite_vertex_y_offset[];
extern u8 flame_strip_sprite_source[];
extern void *flame_transition_sprite_source[];
extern u8 dungeon_resource_buffer[];
extern u32 flame_image_commands[];
extern s32 flame_transition_effect_offsets[];
extern u8 flame_image_load_done[];
extern u8 flame_effect_load_done[];
extern ObjectNodeHeader *flame_transition_object;
void *spawn_flame_slot_g(s16 kind_flags, s16 tile_x, s16 tile_y, s16 part_id);
void update_flame_motion_and_facing(struct ActorRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite);
void dispatch_flame_actions(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *creature);
void advance_flame_path_step(ActorRecord *body, ObjectPosition *unused_position, struct SpriteFrameState *sprite, ActorRecord *actor);
void choose_flame_move(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor_data);
s32 try_flame_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
s16 relink_flame_path(ActorRecord *entity_arg, ObjectPosition *position, SpriteFrameState *secondary_context_arg, s32 force_state_arg);
void finish_flame_tile_move(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void finish_flame_linked_motion(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void complete_flame_attack_animation(ActorRecord *body, struct ObjectPosition *motion, struct SpriteFrameState *sprite, ActorRecord *actor);
void cast_flame_targeted_spell(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void damp_flame_motion_and_recenter(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *entity);
void fade_sprites_and_remove_entity(ActorRecord *actor, ObjectPosition *unused_position, struct SpriteFrameState *sprite, ActorRecord *entity);
void update_flame_hop_shrink(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void advance_flame_removal(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void grow_hopping_flame(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void wait_flame_status_and_animate(ActorRecord *in_actor, ObjectPosition *position, SpriteFrameState *in_sprite, ActorRecord *in_entity);
void wait_for_flame_mp(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *anim, ActorRecord *actor);
void update_flame_parent_motion(ActorRecord *body, ObjectPosition *action, SpriteFrameState *entity, ActorRecord *map_object);
void finish_flame_thrown_travel(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void finish_flame_terrain_move(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void finish_flame_spinning_fall(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void finish_flame_fade_in(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
s32 project_flame_sprite_chain(MonsterTintTransition *initial_payload, ObjectPosition *position, SpriteFrameState *sprite, s32 unused);
s32 append_linked_shaded_point_packets(PointRecord *point, ObjectPosition *position);
void advance_randomized_motion_and_complete(PointRecord *object_data, ObjectPosition *position, SpriteFrameState *sprite);
void spawn_jittered_shaded_point(
    ObjectNodeHeader *source_obj,
    s16 value_34,
    s32 value_28,
    s16 value_52,
    s16 x_offset,
    s16 y_offset,
    s16 z_offset);
/* Textured strip built by the ring updater for the quad draw chain. */
void project_and_queue_textured_quad(FlameStripPiece *quad, ObjectPosition *position, SpriteFrameState *sprite, s16 depth_bias);
s32 project_textured_quad_chain(FlameStripPiece *initial_state, ObjectPosition *position, SpriteFrameState *sprite);
void tick_effect_lifetime(FlameStripPiece *piece);
void update_fading_four_strip_effect(FlameRingSegment *effect, ObjectPosition *origin, SpriteFrameState *sprite);
void create_sixteen_segment_ring(ActorRecord *actor, struct ObjectPosition *center, struct SpriteFrameState *unused_sprite);
void wait_for_flame_action_slot(ActorRecord *entity_data, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, ActorRecord *actor);
void fade_flame_transition_tint(MonsterTintTransition *entity, ObjectPosition *unused_position, SpriteFrameState *sprite);
void advance_flame_transition(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void finish_flame_floor_trap(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
void finish_flame_action_flag(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
enum FlameState {
    FLAME_STATE_REPLACEMENT = 0x17, /* replaced by another monster */
};

#endif
