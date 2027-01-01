#ifndef DUNGEON_SPELL_DEAWALL_H
#define DUNGEON_SPELL_DEAWALL_H
#include "shared/dungeon_effect_views.h"
#include "dungeon/monster/direction_offset.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_part_command.h"
#include "dungeon/effect/sprite/unaligned_direction_steps.h"
#include "shared/entity.h"
#include "shared/vector.h"
#include "dungeon/effect/spell_effect.h"

/* The rotating child circles the target position captured at creation. */
typedef struct RotatingFadeBody {
    /* PAD: Bytes 0x04-0x09, 0x10-0x4B keep the body layout. Nothing uses them after the node is cleared. */
    s16 phase;
    s16 timer;
    u8 pad_04[6];
    s16 radius;
    s16 angle;
    s16 angular_step;
    u8 pad_10[0x3C];
    s32 center_x;
    s32 center_y;
} RotatingFadeBody;
/* Horizontal velocity of the moving effect for each of the eight directions, in units a tick. */
extern const EffectDirectionOffsets transition_direction_offsets;
extern s16 attached_particles_alive;
#define MOVING_COLOR_DRAW_REGISTERED 4 /* MovingColorWork.flags: the node has its drawing routine */

enum DeawallTextureFrame {
    DEAWALL_BASE_U = 0,
    DEAWALL_SHIFTED_U = 1,
};

/* Work at node +0x20 for the moving color effect. */
typedef struct MovingColorWork {
    SpellEffectHeader spell;
    u8 pad_0C[0x6C];
    s16 target_height;
    u8 flags;
    s8 flight_ticks;
    u8 pad_7C[2];
    s16 direction;
    u8 pad_80[2];
    s16 timer;
    u8 pad_84[4];
    s16 initial_ticks;
    s16 ticks_squared;
    u8 pad_8C[6];
    s16 sprite_phase;
    SpritePartTexture sprite_data; /* the body's copy of moving_effect_sprite_command; the renderer's source */
    u8 next_tile_x;
    u8 next_tile_y;
} MovingColorWork;

void update_deawall_spell(MovingColorWork *effect_data, ObjectPosition *effect_pos, SpriteFrameState *effect_display);
void update_rotating_contracting_effect(RotatingFadeBody *anim, ObjectPosition *position, SpriteFrameState *sprite);
void fall_and_fade_attached_point(PointRecord *point, ObjectPosition *position);
void apply_fire_protection_unless_reflected(ActorRecord *target, s32 variant, ActorRecord *caster);
void spawn_falling_attached_point(ObjectNodeHeader *parent, s16 direction, s32 point_color, s16 brightness,
                                  s16 offset_x, s16 offset_y, s16 offset_z);
extern const u8 dungeon_flame_protection_gained_tail_message[];
#endif
