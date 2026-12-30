#ifndef DUNGEON_RESOURCE07_SLOT0_H
#define DUNGEON_RESOURCE07_SLOT0_H
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/system/get_tile_chebyshev_distance_api.h"
#include "engine/entity/effect_slots.h"
struct SpritePartCommand;
struct ActorRecord;
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/actor/spend_actor_mp_api.h"
#include "engine/node/registration.h"
#include "dungeon/monster/sprite_callbacks.h"
#include "engine/graphics/select_sprite_entry_api.h"
struct ObjectPosition;
#include "common.h"
#include "dungeon/actor.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/def_table.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "dungeon/system.h"
#include "engine/node/allocation.h"
#include "dungeon/actor/state.h"
#include "dungeon/item/actor_target.h"
#include "dungeon/player/object.h"
#include "dungeon/actor/status.h"
#include "engine/texture.h"
#include "dungeon/system/random.h"
#include "shared/dungeon_height_query.h"
#include "dungeon/item/get_actor_height_difference_api.h"

struct SpriteFrameState;
#include "dungeon/actor/lifecycle.h"
#include "engine/scene.h"
#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/actor/motion.h"
#include "dungeon/player/object/action_state.h"
struct ObjectNodeHeader;

#include "engine/cd.h"
#include "dungeon/effect/particle.h"

extern u8 grineut_direction_frames[];
extern u8 grineut_sleep_direction_frames[];
extern ActorActionHandler grineut_callbacks[];
extern u8 grineut_alt_direction_frames[];
extern u8 grineut_hurt_direction_frames[];
extern u8 grineut_reset_direction_frames[];
extern u8 grineut_move_direction_frames[];
extern u8 grineut_hop_start_direction_frames[];
extern u8 grineut_hop_direction_frames[];
extern u8 grineut_landing_direction_frames[];
extern u8 grineut_attack_direction_frames[];
extern u8 grineut_spell_direction_frames[];
extern u8 grineut_defeat_direction_frames[];
/* The spawner stands once in each load slot. */
struct ActorRecord *spawn_grineut(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
void update_grineut_motion_and_facing(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *sprite);
void update_grineut_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void choose_grineut_move(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void begin_grineut_tile_hop(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
s16 try_grineut_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void begin_grineut_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
s16 resolve_grineut_turn_choice(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, s32 force_move);
void walk_grineut_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_grineut_hop_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor);
void update_pushed_grineut(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_grineut_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_grineut_spell_cast(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor);
void update_grineut_recoil(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void remove_defeated_grineut(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_grineut_recall(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_grineut_removal(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_grineut_arrival(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_sleeping_monster_and_get_up(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                        ActorRecord *actor);
void wait_grineut_mp_recovery(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor);
void update_carried_grineut(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_thrown_grineut(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void settle_grineut_on_free_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                 ActorRecord *actor);
void update_grineut_random_warp(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor);
void update_grineut_fade_in(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_grineut_floor_trap(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor);
void finish_grineut_fall(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

#endif
