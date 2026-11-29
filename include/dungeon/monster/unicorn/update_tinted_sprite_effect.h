#ifndef DUNGEON_OVL_7F511800_P04_H
#define DUNGEON_OVL_7F511800_P04_H
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "engine/node.h"

/* Color and position retained by the rising tinted sprite. */
typedef struct TintedSpriteEffectBody {
    u8 red;
    u8 green;
    u8 blue;
    u8 pad_03[0x17];
    s16 remaining_ticks;
    u8 pad_1C[0x24];
    s32 origin_x;
    s32 origin_y;
} TintedSpriteEffectBody;

#include "shared/object_node.h"
#include "shared/slus_callbacks.h"

#include "records/Rec_D_80082E80.h"

typedef struct T_801741A0_S_801741A0_0_pre {
    u16 unk_00;
} T_801741A0_S_801741A0_0_pre;   /* the 0x2 bytes before arg0 in func_801741A0, addressed as arg0[-1] */

typedef struct AngularOffsetEffectBody {
    u8 red;
    u8 green;
    u8 blue;
    u8 pad_03[0x17];
    s16 remaining_ticks;
    u8 pad_1C[0x2];
    u16 angle;
    s16 pulse_state;
    u8 pad_22[0x1E];
    s32 center_x;
    s32 center_y;
} AngularOffsetEffectBody;


#include "records/Rec_func_80173CFC_arg1.h"
#include "shared/dungeon_delay_views.h"
struct ObjectNodeHeader;

typedef void (*unicorn_orbit_update_fn)(void *effect, ObjectPosition *position, SpriteFrameState *primitive);


extern void select_record_entry_and_value(void *state, void *entries, short index);
#include "dungeon/effect/sprite/shared_entries.h"
#include "dungeon/effect/sprite/directional_entries.h"
void update_tinted_sprite_effect(TintedSpriteEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite);
void create_tinted_sprite_effect_at(void *unused, ObjectPosition *position_data, SpriteFrameState *unused_primitive);
void update_orbit_height_and_fade_effect(AngularOffsetEffectBody *effect, ObjectPosition *position, SpriteFrameState *primitive);
void create_orbiting_tinted_sprite(void *unused_context, ObjectPosition *origin, SpriteFrameState *unused_param_2, ActorRecord *unused_param_3,
    s16 angle, u16 height_offset);
#endif
