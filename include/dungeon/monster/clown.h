#ifndef DUNGEON_RESOURCE16_SLOT0_H
#define DUNGEON_RESOURCE16_SLOT0_H

#include "engine/scene/command_words.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/actor/spend_actor_mp_api.h"
#include "shared/dungeon_effect_status.h"
#include "dungeon/monster/action_entries.h"
#include "shared/sound_state.h"
#include "dungeon/globals.h"
#include "engine/node/registration.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/system/get_tile_chebyshev_distance_api.h"
#include "shared/dungeon_image_buffer.h"
#include "engine/entity/effect_slots.h"
struct ObjectPosition;
#include "common.h"
#include "dungeon/actor.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/def_table.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "dungeon/actor/animation.h"
#include "dungeon/actor/motion.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "engine/texture.h"
#include "dungeon/actor/status.h"
#include "engine/node/allocation.h"
#include "dungeon/actor/state.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/monster/cyclone.h"
#include "sdk/abs.h"
#include "dungeon/system/random.h"
#include "shared/dungeon_height_query.h"
#include "dungeon/item/get_actor_height_difference_api.h"

struct SpriteFrameState;
struct ObjectPosition;

/* Each Clown spiral sprite keeps its lifetime, angle, center and radius here. It rises and spirals outward, fading
 * near the end. */
typedef struct AngledSourceEffectBody {
    /* PAD: Bytes 0x03-0x19, 0x1C-0x1D, 0x22-0x3F keep the body layout. Nothing uses them after the node is cleared. */
    u8 base_red;
    u8 base_green;
    u8 base_blue;
    u8 pad_03[0x17];
    s16 lifetime;
    u8 pad_1C[0x2];
    s16 angle;
    s16 radius;
    u8 pad_22[0x1E];
    s32 center_x;
    s32 center_y;
} AngledSourceEffectBody;

#include "engine/cd/cd_command_queue.h"
struct ActorRecord;
#include "dungeon/actor/lifecycle.h"
#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/player/object/action_state.h"
struct ObjectNodeHeader;
struct ObjectNodeHeader;

#include "engine/cd.h"

#include "engine/graphics.h"
#include "dungeon/level/unlink_entity_node_api.h"
#include "dungeon/actor/state/create_status_linked_render_effect_api.h"
extern u8 clown_direction_frames[];
extern u8 clown_sleep_direction_frames[];
extern ActorActionHandler clown_callbacks[];
extern u8 clown_hurt_direction_frames[];
extern u8 clown_spell_direction_frames[];
extern u8 clown_reset_direction_frames[];
extern u8 clown_attack_direction_frames[];
extern u8 clown_attack_wind_up_direction_frames[];
extern u8 clown_defeat_direction_frames[];
extern u8 clown_wake_direction_frames[];
extern s16 clown_vertex_y_offset;
#include "dungeon/effect/sprite/shared_entries.h"
#include "engine/node.h"
extern SpritePartCommand *clown_transition_sprite_source;
extern CdReadCommand clown_image_commands;
extern s32 clown_cd_effect_resource_offsets[];
extern u8 clown_image_load_done;
extern u8 clown_cue_seek_done;
struct ActorRecord *spawn_clown(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
void update_clown_motion_and_facing(ActorRecord *entity, struct ObjectPosition *position, SpriteFrameState *sprite);
void update_clown_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void advance_clown_path_step(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                             ActorRecord *actor);
void choose_clown_move(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
s16 try_clown_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void begin_clown_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
s16 resolve_clown_turn_choice(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, s32 force_move);
void walk_clown_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_pushed_clown(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

void update_clown_spell_cast(ActorRecord *body, ObjectPosition *position, struct SpriteFrameState *sprite,
                             ActorRecord *actor);
void update_clown_recoil(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void remove_defeated_clown(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_clown_recall(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_clown_removal(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_clown_arrival(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_sleeping_clown(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void wait_clown_mp_recovery(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_carried_clown(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_thrown_clown(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void settle_clown_on_free_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor);
void update_clown_random_warp(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor);
void finish_clown_fall(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_clown_fade_in(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_clown_floor_trap(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
s32 project_clown_sprite_chain(MonsterTintTransition *initial_payload, struct ObjectPosition *position,
                               struct SpriteFrameState *sprite);
void update_expanding_spiral_effect(AngledSourceEffectBody *effect, ObjectPosition *position,
                                    struct SpriteFrameState *sprite);
void create_clown_spiral_effect(ActorRecord *source, struct ObjectPosition *origin, SpriteFrameState *unused_sprite,
                                ActorRecord *subject, s16 angle, u16 z_offset);
void wait_to_begin_clown_replacement(ActorRecord *body, ObjectPosition *unused_position,
                                     SpriteFrameState *unused_sprite, ActorRecord *actor);
void update_clown_overlay_then_restore_tint(MonsterTintTransition *entity, ObjectPosition *unused_position,
                                            SpriteFrameState *sprite);

void update_clown_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

#endif
