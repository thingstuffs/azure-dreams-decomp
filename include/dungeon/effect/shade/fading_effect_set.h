#include "dungeon/level/tile_flags.h"
#include "engine/scene.h"
#include "shared/sprite_frame_state.h"
#ifndef DUNGEON_OVL_188898C_H
#define DUNGEON_OVL_188898C_H
#include "common.h"

typedef struct LinkedPathEffectBody LinkedPathEffectBody;
#include "m2c_compat.h"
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
/* Stage, spiral parameters, source owner, and grayscale intensity for the expanding effect. */
typedef struct CoordinateSpriteObjectBody {
    u16 phase;
    s16 phase_ticks;
    s16 spell_variant;
    u16 radius;
    u16 angle;
    u16 angular_speed;
    LinkedPathEffectBody *owner;
    u8 brightness;
} CoordinateSpriteObjectBody;
/* Owner link for the delayed fading particle. */
typedef struct DelayAndFadeParticleBody {
    struct LinkedPathEffectBody *owner;
} DelayAndFadeParticleBody;
typedef struct ovl_188898c_818694D4_Motion {
    Fixed1616 x;
    Fixed1616 y;
    Fixed1616 z;
    Fixed1616 dx;
    Fixed1616 dy;
    Fixed1616 dz;
} ovl_188898c_818694D4_Motion;
typedef struct ovl_188898c_818694D4_Lookup {
    u8 pad00[8];
    void *key;
    u8 pad0C[8];
    u16 flags;
    u8 pad16[14];
    u8 cell_x;
    u8 cell_y;
} ovl_188898c_818694D4_Lookup;
struct LinkedPathEffectBody {
    SpellEffectHeader spell;
    s16 pad0C;
    u16 angle;
    s16 timer;
    s16 pad12;
    s16 active;
    u8 ready;
    u8 pad17;
    ObjectPosition saved;
    Fixed1616 target[3];
    u8 pad3C[12];
    s16 cell_x;
    s16 cell_y;
};
extern s32 check_entity_interaction_compatibility(void *kind, void *actor);
extern s32 generate_random_value(void);
extern void advance_sprite_animation_and_textures(void *render_data);
void select_record_entry_and_value(void *state, void *entries, short index);
s32 register_node(); /* Unprototyped: two, three or four arguments; retail reads only the node and draw key. */
#include "shared/sprite_source.h"
struct ObjectNodeHeader;
#include "dungeon/effect/sprite/rising_entries.h"
s32 check_left_tile_and_center_height(s32 x, s32 y, s32 z);
extern u8 D_80025368[];
static __inline__ s32 first_delta_s32_s32(s32 end, s32 start);
void apply_status_to_nearby_actors(s32 x, s32 y, void *kind, s32 flags);
/* Child sprite that fades while keeping its linked spell alive. */
typedef struct GrayscaleFadeSpriteBody {
    LinkedPathEffectBody *owner;
} GrayscaleFadeSpriteBody;
void advance_fading_effect(GrayscaleFadeSpriteBody *effect, ObjectPosition *position, SpriteFrameState *render_data);
void create_randomized_grayscale_effect(LinkedPathEffectBody *owner, ObjectPosition *source_pos, u8 intensity);
void animate_spiral_grayscale_effect(CoordinateSpriteObjectBody *effect, ObjectPosition *position);
void create_coordinate_sprite_object(LinkedPathEffectBody *owner, ObjectPosition *coords);
void shrink_and_brighten_effect(DelayAndFadeParticleBody *state_ref, ObjectPosition *unused, SpriteFrameState *effect);
void create_shrinking_brightening_gray_sprite(LinkedPathEffectBody *owner, ObjectPosition *source_data);
s32 interpolate_shade_and_queue_line(LinkedPathEffectBody *line_data, SpriteFrameState *unused_render_context);
void move_linked_effect_along_path(LinkedPathEffectBody *input_ctrl, ObjectPosition *input_motion, SpriteFrameState *render_data);
#endif
