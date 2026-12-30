#ifndef DUNGEON_ENGINE_TRAP_EFFECTS_H
#define DUNGEON_ENGINE_TRAP_EFFECTS_H
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_source.h"
#include "dungeon/effect/bomb_trap_quad_source.h"
#include "shared/dir_step.h"
#include "shared/dungeon_floor.h"
#include "shared/dungeon_item_entries.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/entity_height_offsets.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "shared/tile_object.h"

/* Tail of the sprite node created by spring_slam_trap and advanced by its bouncing callback. */
typedef struct BouncingTrapEffectBody {
    void *target;
    s16 phase;
    s16 ticks_left;
    s16 hit_direction;
    s16 impact_z;
} BouncingTrapEffectBody;

void update_slam_trap_object(BouncingTrapEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite);

/* Delay, state, and entry index for the monster-den sequence callback. */
typedef struct ClampEntryAndCreateEffectNodeBody {
    u8 pad_00[0x4];
    s16 delay_timer;
    u16 state;
    u8 pad_08[0x4];
    s16 entry_index;
} ClampEntryAndCreateEffectNodeBody;
void update_monster_den_sequence(ClampEntryAndCreateEffectNodeBody *den_event);

/* The trap callback moves a five by five patch between these two height grids. */
typedef struct dungeon_long_lived_trap_effect {
    s16 x;
    s16 y;
    s16 initial[5][5];
    s16 target[5][5];
    s16 timer;
    s16 state;
    s16 delay;
    s16 lowers_ground;
} LongLivedTrapBody;

/* Fade callback body allocated by create_bomb_trap_flash (flags 2).
 * The cleared phase starts brightening; the constructor seeds four steps. */
typedef struct TrapFadeWork {
    s16 phase;
    s16 frames_left;
    s16 angle;
    s16 size_mode;
} TrapFadeWork;
void update_bomb_trap_flash(TrapFadeWork *fade, ObjectPosition *unused_position, SpriteFrameState *sprite);

typedef struct TrapOwnedTimedEffectBody {
    ActorRecord *owner;
    u8 pad_04[2];
    s16 ticks;
} TrapOwnedTimedEffectBody;
void update_go_up_trap_sequence(TrapOwnedTimedEffectBody *trap_state, struct ObjectPosition *motion_state,
                                struct SpriteFrameState *sprite);
void apply_frog_status_after_delay(TrapOwnedTimedEffectBody *body);
void update_reversal_trap_view(s16 *transition);

/* Body of each of the five parts of the bomb trap's explosion: its center and four rays, which alone use direction. */
typedef struct FivePartTargetEffectBody {
    u16 x;
    u16 y;
    s16 z;
    u8 direction;
    u8 ticks_remaining;
} FivePartTargetEffectBody;

typedef void (*FivePartTargetEffectCallback)(FivePartTargetEffectBody *effect);

typedef struct FivePartTargetEffectRecord {
    u8 pad_00[0x10];
    FivePartTargetEffectCallback callback;
    u8 pad_14[0xC];
    FivePartTargetEffectBody body;
} FivePartTargetEffectRecord;

void update_bomb_trap_ray_damage(FivePartTargetEffectBody *effect);
void tick_bomb_trap_duration(FivePartTargetEffectBody *effect);

/* State used by the falling effects installed by spring_prison_trap. */
typedef struct FourOwnerSpriteEffectsBody {
    void *target;
    s16 state;
    s16 timer;
    s16 side_index;
    s16 threshold;
    u16 frame_count;
} FourOwnerSpriteEffectsBody;

void update_prison_trap_side(FourOwnerSpriteEffectsBody *effect, ObjectPosition *position,
                             SpriteFrameState *sprite);

/* Both retail callers pass 0x10 in the second register; the helper ignores it. */
void paralyze_by_prison_trap(ActorRecord *target, s32 unused_mask);

extern u8 bouncing_effect_common_source[];
extern u8 bouncing_effect_rare_source[];
extern struct SpriteSourceEntry chance_trap_burst_parameters[];
extern u8 four_owner_sprite_source[];
extern u8 frog_status_text[];
extern u8 monster_den_spawn_text;
extern u8 owned_tile_center_sprite_sources[];
extern u8 poison_trap_text[17];
extern u8 slow_trap_text[];
extern u8 warp_trap_text[];
extern struct SpriteSourceEntry step_trap_burst_parameters[];
extern u8 trap_first_item_reduced_text[18];
extern u8 trap_first_item_unchanged_text[18];
extern u8 sleep_trap_text[];
extern u8 blinder_trap_text[17];
extern u8 bomb_trap_explosion_index;
extern u8 trap_second_item_reduced_text[18];
extern u8 trap_second_item_unchanged_text[18];
extern u8 go_up_trap_text[];
extern u8 z_transition_already_active_text;
extern u8 z_transition_end_text[];
extern u8 z_transition_flip_text[];
/* Body of the registered tile-center segment quad. */
typedef struct DirectionalTrapBody {
    u8 pad_00[2];
    s16 ticks_left;
    s16 direction;
    s16 paired_segment;
} DirectionalTrapBody;

void update_bomb_trap_ray(DirectionalTrapBody *effect, ObjectPosition *position);

#endif
