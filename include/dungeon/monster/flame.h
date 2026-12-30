#ifndef DUNGEON_RESOURCE06_SLOT0_H
#define DUNGEON_RESOURCE06_SLOT0_H

#include "engine/scene/command_words.h"
#include "engine/graphics/sprite_packet.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "engine/node.h"
#include "engine/graphics.h"
#include "dungeon/actor/spend_actor_mp_api.h"
#include "shared/dungeon_effect_status.h"
#include "dungeon/monster/action_entries.h"
#include "shared/sound_state.h"
#include "dungeon/globals.h"
#include "engine/node/registration.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/system/get_tile_chebyshev_distance_api.h"
#include "shared/dungeon_image_buffer.h"
#include "engine/entity/effect_slots.h"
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
#include "dungeon/system/random.h"
#include "shared/dungeon_height_query.h"
#include "dungeon/item/get_actor_height_difference_api.h"
#include "engine/texture.h"
struct SpriteFrameState;
struct ObjectPosition;
#include "shared/sprite_part_command.h"

#include "engine/cd/cd_command_queue.h"
struct ActorRecord;
#include "dungeon/actor/lifecycle.h"
#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/player/object/action_state.h"
struct ObjectNodeHeader;
struct ObjectNodeHeader;

#include "engine/cd.h"
#include "dungeon/level/unlink_entity_node_api.h"

#include "dungeon/item.h"
#include "dungeon/actor/state/create_status_linked_render_effect_api.h"
#include "dungeon/data.h"
extern u8 flame_direction_frames[];
extern u8 flame_sleep_direction_frames[];
extern ActorActionHandler flame_callbacks[];
extern u8 flame_hurt_direction_frames[];
extern u8 flame_spell_direction_frames[];
extern u8 flame_reset_direction_frames[];
extern u8 flame_attack_direction_frames[];
extern s16 flame_sprite_vertex_y_offset[];
extern SpritePartTexture flame_strip_sprite_source;
extern struct SpritePartCommand *flame_transition_sprite_source[];
extern CdReadCommand flame_image_commands;
extern s32 flame_transition_effect_offsets[];
extern u8 flame_image_load_done[];
extern u8 flame_cue_seek_done[];
extern ObjectNodeHeader *flame_transition_object;
struct ActorRecord *spawn_flame(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
void update_flame_motion_and_facing(struct ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite);
void update_flame_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void advance_flame_path_step(ActorRecord *body, ObjectPosition *unused_position, struct SpriteFrameState *sprite,
                             ActorRecord *actor);
void choose_flame_move(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
s16 try_flame_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
s16 resolve_flame_turn_choice(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, s32 force_move);
void walk_flame_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_pushed_flame(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_flame_attack(ActorRecord *body, struct ObjectPosition *position, struct SpriteFrameState *sprite,
                         ActorRecord *actor);
void update_flame_spell_cast(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_flame_recoil(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_flame_defeat(ActorRecord *body, ObjectPosition *unused_position, struct SpriteFrameState *sprite,
                         ActorRecord *actor);
void update_flame_recall(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_flame_removal(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_flame_arrival(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_sleeping_flame(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void wait_flame_mp_recovery(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_carried_flame(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_thrown_flame(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void settle_flame_on_free_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor);
void update_flame_random_warp(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor);
void update_flame_fade_in(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
s32 project_flame_sprite_chain(MonsterTintTransition *initial_payload, struct ObjectPosition *position,
                               struct SpriteFrameState *sprite);
s32 append_linked_shaded_point_packets(PointRecord *point, ObjectPosition *position);
void update_jittered_shaded_point(PointRecord *point, ObjectPosition *position, SpriteFrameState *sprite);
void spawn_jittered_shaded_point(
    ObjectNodeHeader *source_obj,
    s16 direction,
    s32 point_color,
    s16 brightness,
    s16 x_offset,
    s16 y_offset,
    s16 z_offset);
/* Textured strip built by the ring updater for the quad draw chain. */
void project_and_queue_textured_quad(FlameStripPiece *quad, ObjectPosition *position, SpriteFrameState *sprite,
                                     s16 depth_bias);
s32 project_textured_quad_chain(FlameStripPiece *body, ObjectPosition *position, SpriteFrameState *sprite);
void update_fading_four_strip_effect(RingSegmentBody *effect, ObjectPosition *origin, SpriteFrameState *sprite);
void create_sixteen_segment_ring(ActorRecord *actor, struct ObjectPosition *center,
                                 struct SpriteFrameState *unused_sprite);
void wait_to_begin_flame_replacement(ActorRecord *body, ObjectPosition *unused_position,
                                     SpriteFrameState *unused_sprite, ActorRecord *actor);
void fade_flame_transition_tint(MonsterTintTransition *entity, ObjectPosition *unused_position,
                                SpriteFrameState *sprite);
void update_flame_replacement(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor);
void update_flame_floor_trap(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void finish_flame_fall(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
/* ActorRecord.action_state_flags of this monster. */
enum FlameStateFlags {
    /* A cast attempt requests the cast clip for both sprites, even if the spell needs a retry. */
    FLAME_CAST_CLIP_DUE = 0x1000,
    FLAME_CLIPS_REPEAT = 0x2000, /* set until defeat: a new clip starts when one ends */
    FLAME_SLEEP_FORM = 0x4000, /* asleep and faded once; cleared on waking */
    FLAME_SLEEP_HIDDEN = 0x8000, /* asleep, between two clips */
};

/* The child_index of spawn_flame. */
enum FlameChildIndex {
    /* Give the first child two sprites and update their clips together for sleeping or waking */
    FLAME_CHILD_PAIR = 0,
    /* Attach one sprite with clip 0x1B to part three and check this last group for defeat completion */
    FLAME_CHILD_THIRD = 2,
};

/* Clips used by the two sprite entries in Flame's first child. */
enum FlameChildClip {
    FLAME_CLIP_DEFAULT = 0x19,
    FLAME_CLIP_MIDDLE = 0x1A, /* Start the single sprite attached to the middle child */
    FLAME_CLIP_LAST = 0x1B, /* Start the last child whose animation is checked during defeat */
    FLAME_CLIP_SLEEP = 0x1C,
    FLAME_CLIP_CAST = 0x1D,
    FLAME_CLIP_DEFEAT = 0x23, /* Switch every child sprite to the defeat animation before fading it */
    FLAME_CLIP_ALTERNATE = 0x24
};

/* Child groups and sprite entry counts used by spawn_flame. */
enum FlameChildLayout {
    FLAME_CHILD_SINGLE_ENTRIES = 1, /* Give each remaining child one sprite entry */
    FLAME_CHILD_PAIR_ENTRIES = 2, /* Give the first child two entries whose clips change together */
    FLAME_CHILD_COUNT = 3, /* Create this many groups and revisit them all during defeat */
};

#endif
