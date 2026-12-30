#ifndef DUNGEON_RESOURCE08_SLOT0_H
#define DUNGEON_RESOURCE08_SLOT0_H
#include "engine/scene/command_words.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "engine/node.h"
#include "dungeon/system/get_tile_chebyshev_distance_api.h"
#include "shared/dungeon_image_buffer.h"
#include "engine/entity/effect_slots.h"
struct SpritePartCommand;
struct ActorRecord;

#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/actor/spend_actor_mp_api.h"
#include "shared/dungeon_effect_status.h"
#include "dungeon/monster/sprite_callbacks.h"
#include "dungeon/monster/action_entries.h"
#include "shared/sound_state.h"
#include "dungeon/globals.h"
#include "engine/node/registration.h"
#include "engine/graphics/select_sprite_entry_api.h"
struct ObjectPosition;
struct ObjectPosition;
#include "common.h"
#include "dungeon/actor.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"
#include "shared/def_table.h"
#include "shared/object_flags.h"
#include "shared/dungeon_moving_views.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "dungeon/system.h"
#include "engine/texture.h"
#include "engine/node/allocation.h"
#include "dungeon/actor/state.h"
#include "dungeon/player/object.h"
#include "dungeon/actor/status.h"
#include "sdk/abs.h"
#include "dungeon/system/random.h"
#include "shared/dungeon_height_query.h"
#include "dungeon/item/get_actor_height_difference_api.h"
struct SpriteFrameState;
struct ObjectPosition;

/* The hidden black sprite counts down from 45, emitting a tinted sprite above it on each update until removal. */
typedef struct PositionedSpriteEffectBody {
    /* PAD: Bytes 0x00-0x19 keep the body layout. Nothing uses them after the node is cleared. */
    u8 pad_00[0x1A];
    s16 ticks_remaining;
} PositionedSpriteEffectBody;

#include "engine/cd/cd_command_queue.h"
#include "dungeon/actor/lifecycle.h"
#include "engine/scene.h"
#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/actor/motion.h"
#include "dungeon/player/object/action_state.h"
struct ObjectNodeHeader;
struct ObjectNodeHeader;

#include "engine/cd.h"
#include "dungeon/effect/particle.h"

#include "engine/graphics.h"
#include "dungeon/level/unlink_entity_node_api.h"
#include "dungeon/item.h"
#include "dungeon/actor/state/create_status_linked_render_effect_api.h"
extern u8 griffon_direction_frames[];
extern u8 griffon_sleep_direction_frames[];
extern ActorActionHandler griffon_behavior_handlers[];
extern u8 griffon_alt_direction_frames[];
extern u8 griffon_hurt_direction_frames[];
extern u8 griffon_reset_direction_frames[];
extern u8 griffon_move_direction_frames[];
extern u8 griffon_hop_start_direction_frames[];
extern u8 griffon_hop_direction_frames[];
extern u8 griffon_landing_direction_frames[];
extern u8 griffon_attack_wind_up_direction_frames[];
extern u8 griffon_attack_strike_direction_frames[];
extern u8 griffon_spell_direction_frames[];
extern u8 griffon_defeat_direction_frames[];
extern s16 griffon_sprite_vertex_y_offset[];
extern u8 griffon_tinted_sprite_commands[];
extern struct SpritePartCommand *griffon_transition_sprite_source[];
extern CdReadCommand griffon_image_commands;
extern s32 griffon_cd_effect_resource_offsets[];
extern u8 griffon_image_load_done[];
extern u8 griffon_cue_seek_done[];
struct ActorRecord *spawn_griffon(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
void update_griffon_motion_and_facing(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *sprite);
void update_griffon_turn(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite_or_node,
                         ActorRecord *actor_data);
void advance_griffon_stored_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                 ActorRecord *actor);
void begin_griffon_hop_to_tile(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                               ActorRecord *actor);
s16 try_griffon_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void begin_griffon_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
s16 resolve_griffon_turn_choice(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, s32 force_move);
void walk_griffon_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_griffon_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor);
void update_pushed_griffon(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_griffon_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_griffon_spell_cast(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor);
void update_griffon_recoil(ActorRecord *body, struct ObjectPosition *position, struct SpriteFrameState *sprite,
                           ActorRecord *actor);
void remove_defeated_griffon(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_griffon_recall(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_griffon_removal(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_griffon_arrival(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_sleeping_griffon(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void wait_griffon_mp_recovery(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor);
void update_carried_griffon(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_thrown_griffon(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void settle_griffon_on_free_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                 ActorRecord *actor);
void update_griffon_random_warp(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor);
void update_griffon_fade_in(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
s32 project_griffon_sprite_chain(MonsterTintTransition *initial_payload, struct ObjectPosition *position,
                                 struct SpriteFrameState *sprite);
void spin_and_grow_sprite(u16 *body, ObjectPosition *unused_position, SpriteFrameState *sprite);
void create_tinted_rotated_sprite(PositionedSpriteEffectBody *unused_0, ObjectPosition *source_pos,
                                  SpriteFrameState *unused_sprite, s8 green, u8 red_blue);
void emit_tinted_sprites_and_expire(PositionedSpriteEffectBody *effect, ObjectPosition *position,
                                    SpriteFrameState *sprite);
void create_tinted_sprite_emitter(ActorRecord *unused_actor, ObjectPosition *source_pos,
                                  SpriteFrameState *unused_sprite);
void wait_to_begin_griffon_replacement(ActorRecord *body, ObjectPosition *unused_position,
                                       SpriteFrameState *unused_sprite, ActorRecord *actor);
void finish_griffon_effect_and_tint(MonsterTintTransition *task, ObjectPosition *unused_position,
                                    SpriteFrameState *sprite);
void update_griffon_replacement(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor);
void update_griffon_floor_trap(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor);
void finish_griffon_fall(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

#endif
