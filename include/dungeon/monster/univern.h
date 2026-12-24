#ifndef DUNGEON_RESOURCE17_SLOT0_H
#define DUNGEON_RESOURCE17_SLOT0_H
#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/actor/spend_actor_mp_api.h"
#include "engine/node/registration.h"
#include "dungeon/effect/particle.h"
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
#include "shared/def_table.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/actor_status.h"
#include "shared/position_views.h"
#include "sdk/libgte.h"
#include "dungeon/actor/animation.h"
#include "dungeon/actor/motion.h"
#include "dungeon/system.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "engine/graphics.h"
#include "engine/node/allocation.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/system/get_tile_chebyshev_distance_api.h"
#include "engine/entity/effect_slots.h"
struct SpriteFrameState;

typedef unsigned long R17_8017089C_uptr;











s32 generate_random_value(void);
void select_sprite_entry(void *object, s16 table_index, s16 entry_index);

struct ActorRecord;
struct ObjectPosition;
#include "dungeon/actor/lifecycle.h"
#include "dungeon/item/find_active_rect_containing_point_api.h"
s16 get_actor_height_difference(ActorRecord *left_actor, ActorRecord *right_actor);
s16 check_diagonal_side_height(u16 direction, s16 tile_x, s16 tile_y, s16 height);
s16 check_directional_move_and_terrain(s16, void *, ActorRecord *, u16);
s16 check_entity_interaction_compatibility(ActorRecord *, ActorRecord *);
#include "dungeon/player/object/action_state.h"
struct ObjectNodeHeader;

#include "engine/cd.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/level/unlink_entity_node_api.h"


s32 interpolate_actor_to_terrain_tile(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *sprite, ActorRecord *actor);
extern u8 univern_frame_set[];
#include "dungeon/data.h"
void child_object_update_address(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
extern u8 univern_direction_frames[];
extern u8 univern_alt_spawn_direction_frames[];
extern u8 univern_alt_direction_frames[];
extern ActorActionHandler univern_callbacks[];
extern u8 univern_hurt_direction_frames[];
extern u8 univern_spell_start_direction_frames[];
extern u8 univern_frame_set_1[];
extern u8 univern_attack_windup_direction_frames[];
extern u8 univern_attack_hover_direction_frames[];
extern u8 univern_attack_lunge_direction_frames[];
extern u8 univern_attack_landing_direction_frames[];
extern u8 univern_spell_cast_direction_frames[];
extern u8 univern_defeat_direction_frames[];
extern u8 univern_frame_set_2[];
void *spawn_univern_actor(s16 flags, s16 tile_x, s16 tile_y, s16 spawn_height);
void update_univern_motion_and_facing(ActorRecord *actor, ObjectPosition *motion, struct SpriteFrameState *object);
void dispatch_univern_actions(ActorRecord *body, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *actor);
void advance_univern_stored_path(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *entity, ActorRecord *actor);
void choose_univern_move(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor_data);
s16 try_univern_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite_arg, ActorRecord *actor);
void begin_univern_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *animation, ActorRecord *entity);
s16 relink_univern_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, s32 force_state_arg);
void finish_univern_tile_move(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *source, ActorRecord *actor);
void finish_univern_linked_motion(ActorRecord *state, ObjectPosition *entity, SpriteFrameState *position, ActorRecord *graphic);
void update_staged_movement_and_direction(struct ActorRecord *action, struct ObjectPosition *motion, struct SpriteFrameState *sprite, struct ActorRecord *actor);
void advance_univern_spell_action(ActorRecord *body, ObjectPosition *pos, struct SpriteFrameState *actor, ActorRecord *ent);
void advance_univern_flight(ActorRecord *body, ObjectPosition *motion, struct SpriteFrameState *sprite, ActorRecord *actor);
void advance_univern_defeat_removal(ActorRecord *action, ObjectPosition *motion, SpriteFrameState *sprite,
    ActorRecord *entity);
void shrink_hopping_univern(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor);
void advance_univern_removal(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor);
void finish_univern_hop_and_grow(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor);
void update_sleeping_univern(ActorRecord *body, ObjectPosition *motion_arg, SpriteFrameState *sprite_arg, ActorRecord *entity_arg);
void advance_univern_status_action(ActorRecord *action, ObjectPosition *context, SpriteFrameState *sprite, ActorRecord *entity);
void update_univern_parent_motion(ActorRecord *body, ObjectPosition *action, SpriteFrameState *entity, ActorRecord *map_object);
void finish_univern_thrown_travel(ActorRecord *state, ObjectPosition *entity, SpriteFrameState *position, ActorRecord *graphic);
void finish_univern_terrain_settle(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor);
void update_univern_random_warp(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor);
void finish_univern_fade_in(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor);
void finish_univern_floor_trap(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor);
void finish_univern_action_flag(ActorRecord *body, ObjectPosition *motion, SpriteFrameState *position, ActorRecord *actor);

/* ActorRecord.action_phase of ACTOR_STATE_ASLEEP. */
enum UnivernSleepPhase {
    UNIVERN_SLEEP_BEGIN = 0, /* wait for the end of the running frames; off screen go to WAIT */
    UNIVERN_SLEEP_SINK = 1, /* rise a little, then sink until the height is 0 */
    UNIVERN_SLEEP_WAIT = 2, /* wait asleep */
    UNIVERN_SLEEP_WAKE = 3, /* wait for the end of the first frames after the sleep */
    UNIVERN_SLEEP_GET_UP = 4, /* wait for the end of the next ones, then take off */
    UNIVERN_SLEEP_END = 0x10, /* wait for the end of the last ones, then give control back */
};

/* ActorRecord.action_state_flags of this monster. */
#define UNIVERN_HOVER_SETTLED 0x4000 /* hovering in rhythm again; a spell ends only then */
#define UNIVERN_CLIP_ENDED 0x8000 /* the hover clip ended; the other of the pair starts */

#endif
