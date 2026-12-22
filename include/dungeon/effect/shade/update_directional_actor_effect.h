#ifndef DUNGEON_OVL_7E6B7800_H
#define DUNGEON_OVL_7E6B7800_H
#include "engine/scene.h"
#include "sdk/libc.h"
#include "dungeon/effect/screen.h"
#include "dungeon/effect/screen/direction_angles.h"
#include "sdk/libgte.h"
#include "dungeon/system.h"
#include "engine/node/allocation.h"

struct SpriteFrameState;
#include "common.h"
#include "shared/sprite_source.h"
#include "m2c_compat.h"
#include "shared/tile_object.h"
#include "shared/entity.h"
#include "dungeon/effect/spell_effect.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "records/Rec_D_80082E80.h"
#include "shared/entity_objects.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"

/* State installed by allocate_effect_and_initialize_sprite and advanced by its callback: the node it follows
 * (the caster's), the node it arcs to and the spell's context word, whose bit 0x80 starts the arc. */

typedef struct EffectAndInitializeSpriteBody {
    ObjectNodeHeader *source_node;
    ObjectNodeHeader *target_node;
    u16 *spell_context;
    u16 phase;
    s16 creation_clear; /* zeroed by allocate_effect_and_initialize_sprite; no reader */
    u16 unk_10;
    u16 unk_12;
} EffectAndInitializeSpriteBody;

/* Updates an effect that follows its source, arcs to a target, then grows and brightens. */
/* Allocate an effect and initialize its state and sprite. */


/* Updates a rotating effect, fades and shrinks its sprite, and flags completion. */

typedef struct TexturedOffsetObjectBody {
    struct ThreeWayTargetSpellBody *owner;
    MATRIX transform;
    u16 unk_24;
    u16 unk_26;
    u8 pad_28[0x4];
    s16 radius;
    s16 angle;
    u8 unk_30;
} TexturedOffsetObjectBody;
typedef TexturedOffsetObjectBody Row_8194CD5C_S_8002455C_0;
typedef TexturedOffsetObjectBody Row_8194CF00_S_80024700_0;

/* Creates a textured object from the source and applies a transformed positional offset. */
typedef struct EffectWithEndpointsBody {
    struct ThreeWayTargetSpellBody *owner;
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
    s16 phase;
    s16 angle;
} EffectWithEndpointsBody;

/* Spell state for three directed effects, target tint, and the delayed attack. */
typedef struct ThreeWayTargetSpellBody {
    SpellEffectHeader spell;
    u8 pad_0C[0x2];
    u16 launch_facing;
    u16 elapsed_ticks;
    u8 pad_12[0x2];
    ActorRecord *target;
    u16 ticks_left;
    s16 active_children;
} ThreeWayTargetSpellBody;





/* Updates a three-way effect, selects its target, and animates the target color. */
#include "engine/node/registration.h"

#include "slus.h"
#include "dungeon/item/actor_target.h"
s16 get_surface_height_at_record(ObjectPosition *position);

void D_800240F0(EffectAndInitializeSpriteBody *, struct ObjectPosition *, struct SpriteFrameState *);
void D_8002455C(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);
#include "dungeon/data.h"
void D_80024918(EffectWithEndpointsBody *);
extern M2C_UNK three_way_target_effect_sprite_source;

void update_homing_arc_and_brighten_effect(EffectAndInitializeSpriteBody *effect, struct ObjectPosition *motion, struct SpriteFrameState *sprite);
void allocate_effect_and_initialize_sprite(ObjectNodeHeader *effect_data, u16 *effect_param, void *render_param);
void update_circling_offset_effect(TexturedOffsetObjectBody *effect, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void create_textured_offset_object(EffectWithEndpointsBody *source_object);
void update_textured_offset_effect(EffectWithEndpointsBody *body);
void allocate_effect_with_endpoints(ThreeWayTargetSpellBody *object_value, ObjectPosition *start_pos, ObjectPosition *end_pos,
    s16 setting, MATRIX transform, SVECTOR direction);
void update_three_way_target_effect(ThreeWayTargetSpellBody *effect_arg, ObjectPosition *position);
#include "dungeon/player/actor_sprite_sources.h"
#endif
