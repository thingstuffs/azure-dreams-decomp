#ifndef DUNGEON_OVL_1864800_H
#define DUNGEON_OVL_1864800_H
#include "dungeon/effect/sprite/fading_entries.h"
#include "dungeon/effect/screen.h"
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "modules/dungeon_native_abi.h"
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
    FadingProjectileSpellBody *owner;
    u8 pad_04[0x44];
    u16 timer;
    s16 brightness_step;
    u16 state;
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
    u16 phase;
} StagedColorFlashBody;

typedef struct Vec3 {
    s16 x;
    s16 y;
    s16 z;
} Vec3;

typedef struct ProjectedXY {
    s16 x;
    s16 y;
} ProjectedXY; /* RotTransPers screen-XY output word */

/* UNION: draw_layered_vertical_sprite_chain stores the projection word and reads back its low halfword and
 * its low byte from the same slot. Byte trial: as one s32 the byte read is folded into the register instead
 * of the lbu reload. */
typedef union Scratch {
    s32 word;
    u16 half;
    u8 byte;
} Scratch;

typedef struct VerticalSpriteProjection {
    ProjectedXY endpoints[2];
    Scratch work;
} VerticalSpriteProjection;

extern s32 get_spell_range(s16 entry_index);
extern void *resolve_record_orientation_or_fallback(void *, void *, Vec3 *, s32);
void run_fading_target_projectile(FadingProjectileSpellBody *effect, ObjectPosition *motion, SpriteFrameState *source_render);
void update_staged_color_flash_effect(s32 effect_or_count);
s32 draw_layered_vertical_sprite_chain(StagedColorFlashBody *first_node);
void fade_effect_sprite_to_black(FadingProjectileEffectBody *effect, ObjectPosition *motion, SpriteFrameState *sprite);
#endif
