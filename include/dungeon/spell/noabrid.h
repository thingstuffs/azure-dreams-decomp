#ifndef DUNGEON_SPELL_NOABRID_H
#define DUNGEON_SPELL_NOABRID_H
struct ObjectPosition;
struct SpriteFrameState;
#include "engine/scene.h"
#include "dungeon/effect/sprite/fading_entries.h"
#include "shared/vector.h"
#include "shared/vec3s.h"
#include "dungeon/effect/screen.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect/sprite/unaligned_direction_steps.h"
#include "shared/dungeon_status.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/sprite_source.h"
#include "shared/entity.h"
#include "dungeon/effect/spell_effect.h"
#include "sdk/libgpu.h"
#include "sdk/libgte.h"
#include "sdk/rand.h"

/* Owner and staged fade counters for particles spawned by a fading projectile. */
typedef struct FadingProjectileEffectBody {
    /* PAD: Bytes 0x04-0x47, 0x4E-0x4F keep the body layout. Nothing uses them after the node is cleared. */
    FadingProjectileSpellBody *owner;
    u8 pad_04[0x44];
    s16 timer;
    s16 brightness_step;
    s16 state;
} FadingProjectileEffectBody;

/* The projectile creates one body shared by the flash update and chain draw. */
typedef struct StagedColorFlashBody {
    FadingProjectileSpellBody *owner;
    SVECTOR position;
    u16 step_x;
    u16 step_y;
    u8 pad_10[4];
    u32 colors[5];
    u8 pad_28[2];
    s16 ticks;
    s16 phase;
} StagedColorFlashBody;

void update_noabrid_spell(FadingProjectileSpellBody *effect, ObjectPosition *motion, SpriteFrameState *effect_sprite);
void update_staged_color_flash_effect(StagedColorFlashBody *effect);
s32 draw_layered_vertical_sprite_chain(StagedColorFlashBody *node, struct ObjectPosition *unused_position,
                                       struct SpriteFrameState *unused_sprite);
void fade_effect_sprite_to_black(FadingProjectileEffectBody *effect, ObjectPosition *position,
                                 SpriteFrameState *sprite);
#endif
