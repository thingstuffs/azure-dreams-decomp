#include "engine/scene.h"
#include "dungeon/effect/screen.h"
#include "shared/sprite_frame_state.h"
#ifndef DUNGEON_SPELL_NEASLED_H
#define DUNGEON_SPELL_NEASLED_H
#include "common.h"
#include "dungeon/effect/spell_effect.h"
#include "dungeon/effect/sprite/unaligned_direction_steps.h"
#include "shared/dir_step.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "dungeon/actor.h"
#include "dungeon/item/actor_target.h"
#include "sdk/rand.h"

/* Projectile state installed by the spell effect loader. */
typedef struct DirectionalProjectileBody {
    SpellEffectHeader spell;
    u32 child_flags;
    u8 pad_10[0x34];
    s32 step_x;
    s32 step_y;
    s32 step_z;
    s16 steps_left;
    s16 initial_steps;
} DirectionalProjectileBody;

/* Owner link, countdown, and fade phase shared by the trail and impact particles. */
typedef struct SpriteFadeCountdownBody {
    /* PAD: Bytes 0x04-0x47, 0x4A-0x4B, 0x4E-0x4F keep the body layout. Nothing uses them after the node is cleared. */
    DirectionalProjectileBody *owner;
    u8 pad_04[0x44];
    s16 delay_ticks;
    u8 pad_4A[0x2];
    s16 phase;
} SpriteFadeCountdownBody;

#include "dungeon/effect/sprite/directional_entries.h"
#include "dungeon/effect/sprite/shared_entries.h"
extern SpriteSourceEntry directional_spell_launch_sprite_frames;
void update_neasled_spell(DirectionalProjectileBody *effect, ObjectPosition *position, SpriteFrameState *sprite);
void update_sprite_fade_countdown_effect(SpriteFadeCountdownBody *effect, ObjectPosition *position,
                                         SpriteFrameState *sprite);
void update_rising_damped_sprite_effect(SpriteFadeCountdownBody *body, ObjectPosition *position,
                                        SpriteFrameState *sprite);
#endif
