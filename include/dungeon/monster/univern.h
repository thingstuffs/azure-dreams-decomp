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
#include "dungeon/system/random.h"
#include "shared/dungeon_height_query.h"
#include "dungeon/item/get_actor_height_difference_api.h"
struct SpriteFrameState;

struct ActorRecord;
struct ObjectPosition;
#include "dungeon/actor/lifecycle.h"
#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/player/object/action_state.h"
struct ObjectNodeHeader;

#include "engine/cd.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/level/unlink_entity_node_api.h"

extern u8 univern_spell_effect_direction_frames[];
#include "dungeon/data.h"
extern u8 univern_direction_frames[];
extern u8 univern_sleep_direction_frames[];
extern u8 univern_alt_direction_frames[];
extern ActorActionHandler univern_callbacks[];
extern u8 univern_hurt_direction_frames[];
extern u8 univern_spell_start_direction_frames[];
extern u8 univern_reset_direction_frames[];
extern u8 univern_attack_windup_direction_frames[];
extern u8 univern_attack_hover_direction_frames[];
extern u8 univern_attack_lunge_direction_frames[];
extern u8 univern_attack_landing_direction_frames[];
extern u8 univern_spell_cast_direction_frames[];
extern u8 univern_defeat_direction_frames[];
extern u8 univern_rest_direction_frames[];
struct ActorRecord *spawn_univern(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
void update_univern_motion_and_facing(ActorRecord *actor, ObjectPosition *position, struct SpriteFrameState *sprite);
void update_univern_turn(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void advance_univern_stored_path(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite,
                                 ActorRecord *actor);
void choose_univern_move(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
s16 try_univern_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void begin_univern_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
s16 resolve_univern_turn_choice(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite, s32 force_move);
void walk_univern_to_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_pushed_univern(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_univern_attack(struct ActorRecord *body, struct ObjectPosition *position, struct SpriteFrameState *sprite,
                           struct ActorRecord *actor);
void update_univern_spell_cast(ActorRecord *body, ObjectPosition *position, struct SpriteFrameState *sprite,
                               ActorRecord *actor);
void update_univern_recoil(ActorRecord *body, ObjectPosition *motion, struct SpriteFrameState *sprite,
                           ActorRecord *actor);
void update_univern_defeat(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                           ActorRecord *actor);
void update_univern_recall(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_univern_removal(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_univern_arrival(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_sleeping_univern(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void wait_univern_mp_recovery(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                              ActorRecord *actor);
void update_carried_univern(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_thrown_univern(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void settle_univern_on_free_tile(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                 ActorRecord *actor);
void update_univern_random_warp(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                ActorRecord *actor);
void update_univern_fade_in(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_monster_floor_trap(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                               ActorRecord *actor);
void finish_monster_fall(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);

/* ActorRecord.action_phase of ACTOR_STATE_ASLEEP. */
enum UnivernSleepPhase {
    UNIVERN_SLEEP_BEGIN = 0, /* wait for the end of the running frames; off screen go to WAIT */
    UNIVERN_SLEEP_SINK = 1, /* rise a little, then sink until the height is 0 */
    UNIVERN_SLEEP_WAIT = 2, /* wait asleep */
    UNIVERN_SLEEP_WAKE = 3, /* wait for the first frames after the sleep to end; off screen, go on at once */
    UNIVERN_SLEEP_GET_UP = 4, /* wait for the next ones to end, or for the sprite to go off screen, then take off */
    UNIVERN_SLEEP_END = 0x10, /* wait for the last ones to end, or for the sprite to go off screen, then give control
                               * back */
};

/* Clearances above the sampled floor in world units. Smaller Z is higher. */
enum UnivernHover {
    UNIVERN_MIN_CLEARANCE = 48,
    UNIVERN_MAX_CLEARANCE = 58,
    UNIVERN_BOB_PERIOD = 21,
    UNIVERN_BOB_SHIFT = 8,
    UNIVERN_SPELL_BOB_SHIFT = 10,
};

/* ActorRecord.action_state_flags of this monster. */
#define UNIVERN_HOVER_SETTLED 0x4000 /* Spell recovery waits for this flag, set at bob frame 2 or offscreen. */
#define UNIVERN_CLIP_ENDED 0x8000 /* the hover clip ended; the other of the pair starts */

#endif
