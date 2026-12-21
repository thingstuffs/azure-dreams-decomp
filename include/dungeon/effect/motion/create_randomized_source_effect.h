#ifndef DUNGEON_OVL_193C848_H
#define DUNGEON_OVL_193C848_H
#include "shared/sprite_part_command.h"
#include "dungeon/effect/spell_effect.h"
#include "dungeon/level/tile_flags.h"
#include "dungeon/effect/screen.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "m2c_compat.h"
#include "shared/object_flags.h"
#include "records/Rec_D_80082E80.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/entity_height_offsets.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "sdk/libgte.h"
#include "dungeon/level.h"
#include "sdk/abs.h"
#include "sdk/rand.h"

/* Advance the motion counter, update status flags, and move the position. */

/* Body of the spell effect that moves to its caster's target, lifts and spins the target and applies the
   attack. The radial and rotating sprites it creates keep it as their parent: they read its timer, travel
   frames, target height and target position, and count their updates in child_updates, which it clears
   every frame and waits on before it ends. */
typedef struct TargetLiftSpellBody {
    SpellEffectHeader spell;
    u8 pad_0C[0x2];
    u16 direction;
    s16 timer;
    s16 unk_12;
    s16 child_updates;
    u16 target_ground_height;
    u16 saved_facing;
    s16 added_property_flag;
    ActorRecord *target;
    ObjectPosition *target_position;
    SpriteFrameState *target_sprite;
    s32 saved_z;
} TargetLiftSpellBody;

typedef struct RandomizedSourceEffectBody {
    TargetLiftSpellBody *parent;
    u16 unk_04;
    u16 unk_06;
    s16 heading;
    s16 radius;
} RandomizedSourceEffectBody;

/* Allocate and initialize an object with randomized state and data copied from its source. */

/* Updates object motion and timers through movement, waiting, falling, and completion states. */
typedef struct ScaledRotatingEffectBody {
    TargetLiftSpellBody *parent;
    u8 pad_04[0xA];
    u16 phase;
    u16 timer;
    s16 unk_12;
    s16 move_frames;
    s16 wait_frames;
} ScaledRotatingEffectBody;

/* Scratch storage for the orientation result and its movement deltas. */
typedef struct RandomSourceMotionScratch {
    ObjectPosition destination; /* fallback tile center when there is no target */
    s16 movement_delta[3];
    u8 tail[2];
} RandomSourceMotionScratch;

/* Updates effect movement, target spinning, and completion across animation states. */
s32 resolve_record_orientation_or_fallback(void *, void *, void *, s32);
void initialize_timed_motion_step(u16, u32);
#include "slus.h"
void drain_audio_commands_and_service_channels(void);
extern u8 D_80024048[];
#include "modules/dungeon_ovl_1852800.h"
#include "shared/entity.h"
void D_80024288(ScaledRotatingEffectBody *, ObjectPosition *, SpriteFrameState *);
extern SpritePartCommand scaled_rotating_effect_commands;
extern s32 clipped_sprite_renderer_address(u8 *first_data, s32 link_value, SpriteFrameState *value_record);
void move_sprite_in_radial_direction(RandomizedSourceEffectBody *motion, ObjectPosition *position, SpriteFrameState *status);
void *create_randomized_source_effect(TargetLiftSpellBody *parent);
void advance_scaled_rotating_effect(ScaledRotatingEffectBody *object, ObjectPosition *motion, SpriteFrameState *effect);
void * create_scaled_rotating_effect(TargetLiftSpellBody *parent, ObjectPosition *parent_position);
void update_actor_effect_sequence(TargetLiftSpellBody *effect, ObjectPosition *position, SpriteFrameState *render);
#endif
