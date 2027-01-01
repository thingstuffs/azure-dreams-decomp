#ifndef MODULE_DUNGEON_OVL_E0365C_H
#define MODULE_DUNGEON_OVL_E0365C_H

#include "dungeon/level/terrain_surface_height_api.h"
#include "shared/dungeon_height_query.h"
#include "dungeon/actor/position.h"
#include "dungeon/item/get_actor_height_difference_api.h"
#include "dungeon/actor/spend_actor_mp_api.h"
#include "dungeon/player/object/pending_activity.h"
#include "dungeon/monster/action_effects.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "dungeon/system/get_tile_chebyshev_distance_api.h"
#include "engine/entity/effect_slots.h"
#include "engine/node/registration.h"
#include "engine/node/allocation.h"
struct ActorRecord;
#include "dungeon/level/tile_flags.h"
struct SpriteFrameState;
struct ObjectPosition;
struct ObjectPosition;
#include "sdk/libc.h"
#include "dungeon/system.h"
#include "dungeon/actor/state.h"
#include "dungeon/actor/status.h"
#include "shared/dungeon_sprite_data.h"
#include "engine/graphics.h"
#include "engine/texture.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

#include "common.h"
#include "dungeon/actor.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dungeon_floor.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/def_table.h"
#include "shared/slus_callbacks.h"
#include "sdk/abs.h"
#include "sdk/libgte.h"
#include "dungeon/system/random.h"
struct ObjectPosition;
struct SpriteFrameState;

extern u8 volcano_direction_frames[8], volcano_sleep_direction_frames[8];

typedef struct E_80171E10_Ent E_80171E10_Ent;

/* Direction frames of Volcano: the move set for steps along a path and while it is carried awake, the other while it sleeps
 * or waits for MP to return. */

extern u8 volcano_move_direction_frames[8], volcano_sleep_direction_frames[8];

static __inline__ u16 offset_coord(u16 coord, u16 offset) {
    return coord + offset;
}

static __inline__ u16 set_flags(u16 value, u16 flags) {
    return value | flags;
}

/* Body of the growing gray sprite node made by create_gray_sprite_ahead: an update counter and the
 * source actor's facing direction (0-7) that picks the tile ahead. */
typedef struct GrowingGraySpriteBody {
    s16 age_ticks;
    s16 direction;
} GrowingGraySpriteBody;

extern u8 volcano_move_direction_frames[];
extern u8 volcano_idle_direction_frames[];
extern u8 volcano_hop_start_direction_frames[8];
extern u8 volcano_reset_direction_frames[];
extern u8 volcano_sleep_direction_frames[];
extern u8 volcano_attack_direction_frames[];
extern u8 volcano_hurt_direction_frames[];
extern u8 volcano_defeat_direction_frames[];
extern u8 volcano_create_rock_direction_frames[];
extern u8 volcano_spell_direction_frames[];
extern ActorActionHandler volcano_callbacks[];
extern u8 volcano_rock_spawn_suffix_text[];
extern u8 volcano_action_suffix_text[];
#include "engine/cd.h"

#include "dungeon/item/message/buffer.h"
#include "dungeon/item/find_active_rect_containing_point_api.h"
/* Both summon outcomes recenter Volcano on its tile. */
#include "dungeon/player/object/set_record_integer_tile_center_api.h"
#include "dungeon/player/object.h"

struct ObjectNodeHeader;
#include "dungeon/actor/lifecycle.h"
#include "dungeon/actor/motion.h"

struct ActorRecord *spawn_volcano(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
void update_volcano_motion_and_facing(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *sprite);
void update_volcano_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void choose_volcano_move(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void advance_actor_path_step(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void begin_volcano_hop_to_tile(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                               ActorRecord *actor);
s16 try_volcano_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void begin_volcano_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
s32 try_begin_volcano_rock_creation(ActorRecord *body, ObjectPosition *source_pos, SpriteFrameState *sprite,
                                    ActorRecord *actor);
void begin_volcano_rock_creation_failure(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                         ActorRecord *actor);
void walk_volcano_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_volcano_hop_to_tile(ActorRecord *body, ObjectPosition *position, struct SpriteFrameState *sprite,
                                ActorRecord *actor);
void update_pushed_volcano(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_volcano_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_volcano_spell_cast(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor);
void update_volcano_recoil(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void remove_defeated_volcano(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_volcano_recall(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_volcano_removal(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_volcano_arrival(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_sleeping_monster_and_resume_at_once(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                                ActorRecord *actor);
void wait_monster_mp_recovery_and_resume_at_once(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                                 ActorRecord *actor);
void update_carried_volcano(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_thrown_actor_and_trap(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                  ActorRecord *actor);
void settle_volcano_on_free_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                 ActorRecord *actor);
void update_volcano_random_warp(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor);
void update_volcano_fade_in(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_volcano_floor_trap(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor);
void finish_monster_fall_on_nonzero(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                    ActorRecord *actor);
void update_volcano_summon_without_rock(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                        ActorRecord *actor);
s16 resolve_volcano_turn_choice(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, s32 force_move);
void update_gray_sprite_burst_effect(void *body, ObjectPosition *position, SpriteFrameState *sprite);
void create_four_gray_sprite_effects(ActorRecord *actor, ObjectPosition *source_position,
                                     SpriteFrameState *source_sprite);
void update_growing_gray_sprite_effect(GrowingGraySpriteBody *body, ObjectPosition *unused_position,
                                       SpriteFrameState *sprite);
ObjectNodeHeader *create_gray_sprite_ahead(ActorRecord *actor, ObjectPosition *initial_position,
                                           SpriteFrameState *source_sprite);
void display_formatted_actor_message(ActorRecord *actor);
void display_entity_action_message(ActorRecord *actor);
/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
enum VolcanoState {
    VOLCANO_STATE_CREATE_ROCK = 0x17, /* create a rock on the tile ahead */
    VOLCANO_STATE_CREATE_ROCK_FAILED = 0x18, /* the same gesture and MP cost, but no rock */
};

/* ActorRecord.action_phase of the action with which Volcano creates a rock (MONSTER_ROCK), and of its failure. */
enum VolcanoSummonPhase {
    VOLCANO_SUMMON_BEGIN = 0, /* go to FINISH when it is off screen */
    VOLCANO_SUMMON_CALL = 1, /* at a step to frame 8, at the end of the frames or off screen show the message and the
                              * smoke */
    VOLCANO_SUMMON_FINISH = 2, /* at the end of the frames or off screen, create the monster if there is one; spend 4 MP
                                * in either case */
};

/* Return values of try_begin_volcano_rock_creation. */
enum VolcanoRockResult {
    VOLCANO_ROCK_DEFERRED = -1, /* Wait for turn processing or the dungeon action slot before trying again */
    VOLCANO_ROCK_REJECTED = 0, /* Use the failed gesture when placement or the spawn limit blocks the rock */
    VOLCANO_ROCK_STARTED = 1, /* Start the rock creation gesture on the tile ahead */
};

/* Values of SpriteFrameState.frame_index (Volcano summon). */
/* Stepping onto frame eight triggers the summon message, sound and gray sprites in both variants */
#define VOLCANO_SUMMON_CALL_FRAME 8

#endif
