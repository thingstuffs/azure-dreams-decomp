#include "dungeon/level/tile_flags.h"
#include "engine/scene.h"
#include "shared/sprite_frame_state.h"
#ifndef DUNGEON_SPELL_NOAPOISON_H
#define DUNGEON_SPELL_NOAPOISON_H
#include "common.h"
#include "engine/node/registration.h"
#include "dungeon/system/random.h"
#include "dungeon/player/object.h"

typedef struct LinkedPathEffectBody LinkedPathEffectBody;
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "dungeon/effect/spell_effect.h"
#include "shared/slus_callbacks.h"
#include "shared/gpu_packets.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "dungeon/level.h"
#include "dungeon/system.h"
#include "sdk/abs.h"
/* CoordinateSpriteObjectBody.phase */
enum SpiralTrailPhase {
    SPIRAL_TRAIL_RISE = 0,
    SPIRAL_TRAIL_WIDEN = 1, /* turns faster and faster */
    SPIRAL_TRAIL_DARKEN = 2,
    SPIRAL_TRAIL_END = 3,
};

/* Stage, spiral parameters, source owner, and grayscale intensity for the expanding effect. */
typedef struct CoordinateSpriteObjectBody {
    s16 phase;
    s16 phase_ticks;
    s16 spell_variant;
    s16 radius;
    s16 angle;
    u16 angular_speed;
    LinkedPathEffectBody *owner;
    u8 brightness;
} CoordinateSpriteObjectBody;
/* Body of a shrinking, brightening sprite: the owner it counts itself active on, and marks ready when its animation
 * ends. */
typedef struct DelayAndFadeParticleBody {
    struct LinkedPathEffectBody *owner;
} DelayAndFadeParticleBody;
struct LinkedPathEffectBody {
    SpellEffectHeader spell;
    s16 pad0C;
    s16 direction;
    s16 timer;
    s16 pad12;
    s16 child_updates;
    u8 ready;
    u8 pad17;
    ObjectPosition saved;
    Fixed1616 target[3];
    u8 pad3C[12];
    s16 cell_x;
    s16 cell_y;
};
#include "engine/graphics/sprite_animation.h"
#include "shared/sprite_source.h"
struct ObjectNodeHeader;
#include "dungeon/effect/sprite/rising_entries.h"
extern u8 shrinking_gray_sprite_animation_list[];
#include "dungeon/effect/fading_motion_helpers.h"
/* Child sprite that fades while keeping its linked spell alive. */
typedef struct GrayscaleFadeSpriteBody {
    LinkedPathEffectBody *owner;
} GrayscaleFadeSpriteBody;
void update_fading_effect(GrayscaleFadeSpriteBody *effect, ObjectPosition *position, SpriteFrameState *sprite);
void create_randomized_grayscale_effect(LinkedPathEffectBody *owner, ObjectPosition *source_pos, u8 intensity);
void animate_spiral_grayscale_effect(CoordinateSpriteObjectBody *effect, ObjectPosition *position);
void create_grayscale_spiral_effect(LinkedPathEffectBody *owner, ObjectPosition *coords);
void shrink_and_brighten_effect(DelayAndFadeParticleBody *particle, ObjectPosition *unused_position,
                                SpriteFrameState *sprite);
void create_shrinking_brightening_gray_sprite(LinkedPathEffectBody *owner, ObjectPosition *origin);
s32 interpolate_shade_and_queue_line(LinkedPathEffectBody *line_data, SpriteFrameState *unused_sprite);
void update_noapoison_spell(LinkedPathEffectBody *input_ctrl, ObjectPosition *position, SpriteFrameState *sprite);
#endif
