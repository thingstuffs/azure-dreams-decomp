#ifndef DUNGEON_SPELL_HEAT_WAVE_H
#define DUNGEON_SPELL_HEAT_WAVE_H
#include "engine/scene.h"
#include "sdk/libc.h"
#include "dungeon/effect/screen.h"
#include "shared/vector.h"
#include "sdk/libgte.h"
#include "dungeon/system.h"
#include "engine/node/allocation.h"

struct SpriteFrameState;
#include "common.h"
#include "shared/sprite_source.h"
#include "shared/tile_object.h"
#include "shared/entity.h"
#include "dungeon/effect/spell_effect.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "shared/entity_objects.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"

/* State installed by create_homing_arc_sprite and advanced by its callback: the node it follows
 * (the caster's), the node it arcs to and the spell's context word, whose bit 0x80 starts the arc. */

typedef struct EffectAndInitializeSpriteBody {
    ObjectNodeHeader *source_node;
    ObjectNodeHeader *target_node;
    u16 *spell_context;
    s16 phase;
    s16 creation_clear; /* zeroed by create_homing_arc_sprite; no reader */
    s16 phase_ticks_left;
    u16 elapsed_ticks; /* counted, not read */
} EffectAndInitializeSpriteBody;

/* Updates a rotating effect, fades and shrinks its sprite, and flags completion. */

typedef struct TexturedOffsetObjectBody {
    struct PlacedEffectSpellBody *owner;
    MATRIX transform;
    u16 angle_x_raw; /* 16 times the x angle; nothing writes it */
    u16 angle_y_raw; /* 16 times the y angle; nothing writes it */
    u8 pad_28[0x4];
    s16 radius;
    s16 angle;
    u8 first_update;
} TexturedOffsetObjectBody;

/* Body of an emitter that leaves a start point, moving each tick by an eighth of the way to an end point, spawns a
 * circling offset object each time and ends after nine ticks. */
typedef struct EffectWithEndpointsBody {
    struct PlacedEffectSpellBody *owner;
    s32 end_x;
    s32 end_y;
    s32 end_z;
    u8 pad_10[0xC];
    s32 start_x;
    s32 start_y;
    s32 start_z;
    u8 pad_28[0xC];
    s32 pos_x;
    s32 pos_y;
    s32 pos_z;
    s32 step_x;
    s32 step_y;
    s32 step_z;
    MATRIX transform;
    SVECTOR direction;
    s16 ticks;
    u16 initial_orbit_angle;
    u16 radius;
} EffectWithEndpointsBody;

/* Updates a three-way effect, selects its target, and animates the target color. */
#include "engine/node/registration.h"

#include "slus.h"
#include "dungeon/item/actor_target.h"

#include "dungeon/data.h"
extern SpritePartCommand three_way_target_effect_sprite_source[];

void update_homing_arc_and_brighten_effect(EffectAndInitializeSpriteBody *effect, struct ObjectPosition *position,
                                           struct SpriteFrameState *sprite);
void create_homing_arc_sprite(ObjectNodeHeader *source_node, u16 *spell_context, SpritePartCommand *sprite_source);
void update_circling_offset_effect(TexturedOffsetObjectBody *effect, struct ObjectPosition *position,
                                   struct SpriteFrameState *sprite);
void create_textured_offset_object(EffectWithEndpointsBody *source_object);
void move_emitter_and_spawn_orbit_sprites(EffectWithEndpointsBody *body);
void create_effect_with_endpoints(PlacedEffectSpellBody *owner, ObjectPosition *start_pos, ObjectPosition *end_pos,
                                  s16 phase, MATRIX transform, SVECTOR direction);
void update_heat_wave_spell(PlacedEffectSpellBody *effect_arg, ObjectPosition *position);
#include "dungeon/player/actor_sprite_sources.h"

/* The two spells use the same rotations and substitute one for either zero divisor. */
static __inline__ void compute_spell_direction_angles(s16 start_x, s16 start_y, s16 start_z, s16 end_x, s16 end_y,
                                                      s16 end_z, s16 *angles) {
    IntVector3 delta;
    s32 divisor;

    delta.x = end_x - start_x;
    delta.y = end_y - start_y;
    delta.z = end_z - start_z;

    divisor = delta.z;
    if (divisor == 0) {
        divisor = 1;
    }
    angles[0] = -ratan2(delta.y, divisor);

    divisor = SquareRoot0(delta.y * delta.y + delta.z * delta.z);
    if (divisor == 0) {
        divisor = 1;
    }
    angles[1] = ratan2(delta.x, divisor);
    angles[2] = 0;
}

#endif
