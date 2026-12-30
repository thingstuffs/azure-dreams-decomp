#ifndef MODULE_DUNGEON_OVL_CB3000_H
#define MODULE_DUNGEON_OVL_CB3000_H
#include "engine/scene/command_words.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "engine/node.h"
#include "dungeon/actor/spend_actor_mp_api.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/system/get_tile_chebyshev_distance_api.h"
#include "shared/dungeon_image_buffer.h"
#include "engine/entity/effect_slots.h"
struct ActorRecord;

#include "shared/dungeon_effect_status.h"
#include "shared/sound_state.h"
#include "dungeon/globals.h"
#include "engine/node/registration.h"
struct ObjectPosition;
struct ObjectPosition;
#include "common.h"
#include "dungeon/actor.h"
#include "shared/sprite_frame_state.h"
#include "shared/slus_callbacks.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/tile_object.h"
#include "shared/dungeon_floor.h"
#include "shared/entity.h"
#include "shared/record_ptrs.h"
#include "shared/def_table.h"
#include "dungeon/system.h"
#include "engine/texture.h"
#include "dungeon/actor/status.h"
#include "dungeon/actor/state.h"
#include "sdk/abs.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "sdk/rand.h"

struct ObjectPosition;
struct SpriteFrameState;

#include "dungeon/monster/block/expand_shrink_effect.h"
#include "dungeon/modules.h"
#include "dungeon/system/random.h"
#include "shared/dungeon_height_query.h"
#include "dungeon/item/get_actor_height_difference_api.h"
#include "dungeon/player/object.h"

#include "engine/cd/cd_command_queue.h"

#include "dungeon/data.h"
#include "sdk/memory.h"
extern u8 block_move_direction_frames[];
extern u8 block_direction_frames[];
extern u8 block_hurt_direction_frames[8];
extern u8 block_hop_start_direction_frames[8];
extern u8 block_hop_direction_frames[];
extern u8 block_landing_direction_frames[];
extern u8 block_attack_direction_frames[];
extern u8 block_defeat_direction_frames[];
extern u8 block_spell_direction_frames[8];
extern u8 block_reset_direction_frames[8];
extern u8 block_sleep_direction_frames[];
extern u8 block_status_frames[];
extern CdReadCommand block_image_commands;
extern s16 block_fade_vertex_y_offset;
extern s32 block_cd_effect_resource_offsets[];
extern SpritePartTexture block_rotated_effect_sprite_source_template;
extern u8 block_radial_band_sprite_source_template[12];
extern ActorActionHandler block_callbacks[];
extern SpritePartTexture block_spell_effect_sprite_source_template;
extern u8 block_image_load_done;
extern u8 block_cue_seek_done;
extern SpritePartCommand *block_transition_sprite_source;
#include "engine/cd.h"
#include "engine/graphics.h"
#include "dungeon/level/unlink_entity_node_api.h"
#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/item.h"
#include "dungeon/player/object/set_record_integer_tile_center_api.h"
#include "dungeon/player/object/action_state.h"

struct ObjectNodeHeader;
#include "dungeon/actor/lifecycle.h"
#include "dungeon/actor/motion.h"

#include "dungeon/actor/state/create_status_linked_render_effect_api.h"
#include "dungeon/effect.h"

void init_additive_gray_sprite(ObjectNodeHeader *object, ActorRecord *owner, ObjectPosition *source_coords);
struct ActorRecord *spawn_block(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
void update_block_motion_and_facing(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *sprite);
void update_block_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void advance_actor_stored_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor);
void begin_block_hop_to_tile(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                             ActorRecord *actor);
s16 try_begin_adjacent_actor_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                    ActorRecord *actor);
void begin_unchecked_directional_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                        ActorRecord *actor);
s16 resolve_block_turn_choice(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, s32 force_move);
void walk_block_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void update_pushed_block(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void update_block_spell_cast(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                             ActorRecord *actor);
void update_block_recoil(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void remove_defeated_block(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_block_recall(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_block_removal(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_block_arrival(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_sleeping_block(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void wait_block_mp_recovery(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_carried_block(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_thrown_block(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void settle_block_on_free_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor);
void update_block_random_warp(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor);
void update_block_fade_in(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void fade_timed_primitive_effect(TimedPrimitiveFade *effect, ObjectPosition *unused_position, SpriteFrameState *sprite);
struct RadialBandSegment;
void create_randomized_rotated_effect(struct RadialBandSegment *unused_context, ObjectPosition *source_pos,
                                      SpriteFrameState *unused_sprite, s16 scale);
void project_visible_effect_quad(struct RadialBandSegment *body, ObjectPosition *position, SpriteFrameState *sprite,
                                 s16 depth_bias);
s32 project_linked_effect_quads(struct RadialBandSegment *segment, ObjectPosition *position, SpriteFrameState *sprite);
void update_radial_effect_band(struct RadialBandSegment *effect, ObjectPosition *position, SpriteFrameState *sprite);
void create_radial_effect_bands(ActorRecord *owner, struct ObjectPosition *origin, SpriteFrameState *unused_sprite);
void begin_block_replacement(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *unused_sprite,
                             ActorRecord *actor);
void finish_sprite_and_restore_tint(MonsterTintTransition *task, ObjectPosition *unused_position,
                                    struct SpriteFrameState *sprite);
void update_block_replacement(ActorRecord *body, struct ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor);
void update_block_floor_trap(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void resume_actor_after_action_flag(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                    ActorRecord *actor);

void update_block_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor);

void update_block_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

#endif
