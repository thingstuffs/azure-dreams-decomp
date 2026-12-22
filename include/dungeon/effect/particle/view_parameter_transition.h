#ifndef DUNGEON_OVL_188E800_H
#define DUNGEON_OVL_188E800_H
#include "shared/dungeon_effect_views.h"
#include "dungeon/monster/direction_offset.h"
#include "shared/sprite_frame_state.h"
#include "shared/sprite_part_command.h"
#include "modules/dungeon_native_abi.h"
#include "shared/entity.h"
#include "shared/vector.h"
#include "dungeon/effect/spell_effect.h"

/* The rotating child circles the target position captured at creation. */
typedef struct RotatingFadeBody {
    /* PAD: Bytes 0x04-0x09, 0x10-0x4B keep the body layout. No use after node clearing in source or traces. */
    s16 phase;
    u16 timer;
    u8 pad_04[6];
    s16 radius;
    s16 angle;
    u16 angular_step;
    u8 pad_10[0x3C];
    s32 center_x;
    s32 center_y;
} RotatingFadeBody;
/* Each native module importing these text bytes declares them in a header of its own module contract. */
extern const u8 no_effect_target_prefix[48];
extern const u8 no_effect_target_period[4];
extern const EffectDirectionOffsets transition_direction_offsets;
extern s16 attached_particles_alive;
/* Work at node +0x20 for the moving color effect. The two views keep
 * signed flight arithmetic and unsigned countdown updates on the same bytes. */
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

void update_moving_effect_particles_and_cleanup(MovingColorWork *effect_data, ObjectPosition *effect_pos, SpriteFrameState *effect_display);
s32 draw_linked_brightness_points(PointRecord *start_node, ObjectPosition *start_coords);
void advance_rotating_fading_effect(RotatingFadeBody *anim, ObjectPosition *position, SpriteFrameState *sprite);
void lift_attached_particle_above_terrain_and_age(PointRecord *state, ObjectPosition *position);
void try_apply_fire_protect_status(ActorRecord *entity, s32 effect_param, ActorRecord *actor);
void spawn_parent_attached_effect( ObjectNodeHeader *source, s16 field_34, s32 field_28, s16 field_52, s16 offset_x, s16 offset_y, s16 offset_z);
extern s32 dungeon_flame_protection_gained_tail_message;
#endif
