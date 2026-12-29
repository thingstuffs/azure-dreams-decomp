#ifndef DUNGEON_OVL_193C848_H
#define DUNGEON_OVL_193C848_H
#include "engine/scene.h"
#include "engine/audio.h"
#include "shared/sprite_part_command.h"
#include "dungeon/effect/spell_effect.h"
#include "dungeon/level/tile_flags.h"
#include "dungeon/effect/screen.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "m2c_compat.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/entity_height_offsets.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "sdk/libgte.h"
#include "dungeon/level.h"
#include "sdk/abs.h"
#include "sdk/rand.h"

/* Body of the spell effect that moves to its caster's target, lifts and spins the target and applies the
   attack. The radial and rotating sprites it creates keep it as their parent: they read its timer, travel
   frames, target height and target position, and count their updates in child_updates, which it clears
   every frame and waits on before it ends. */
typedef struct TargetLiftSpellBody {
    SpellEffectHeader spell;
    u8 pad_0C[0x2];
    s16 direction;
    s16 timer;
    s16 travel_frames;
    s16 child_updates;
    s16 target_ground_height;
    u16 saved_facing;
    s16 added_motion_held;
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
    s16 radial_step;
} RandomizedSourceEffectBody;

/* Body of the sprite that create_scaled_rotating_effect makes: it moves, waits, rises and is removed. */
typedef struct ScaledRotatingEffectBody {
    TargetLiftSpellBody *parent;
    u8 pad_04[0xA];
    s16 phase;
    s16 timer;
    s16 unk_12;
    s16 move_frames;
    s16 wait_frames;
} ScaledRotatingEffectBody;

/* Scratch storage for the orientation result and its movement deltas. */
typedef struct RandomSourceMotionScratch {
    ObjectPosition destination; /* where it flies when there is no target: on the far edge or corner, in its direction, of the last tile reached */
    SVECTOR movement_delta;
} RandomSourceMotionScratch;

/* Updates effect movement, target spinning, and completion across animation states. */
#include "slus.h"
void D_80024048(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
#include "modules/dungeon_ovl_1852800.h"
#include "shared/entity.h"
extern SpritePartCommand scaled_rotating_effect_commands;
void move_sprite_in_radial_direction(RandomizedSourceEffectBody *motion, ObjectPosition *position, SpriteFrameState *sprite);
void *create_random_heading_sprite_at_target(TargetLiftSpellBody *parent);
void advance_scaled_rotating_effect(ScaledRotatingEffectBody *body, ObjectPosition *motion, SpriteFrameState *sprite);
void * create_scaled_rotating_effect(TargetLiftSpellBody *parent, ObjectPosition *parent_position);
void update_lograve_spell(TargetLiftSpellBody *effect, ObjectPosition *position, SpriteFrameState *sprite);
#endif
