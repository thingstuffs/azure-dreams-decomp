#ifndef DUNGEON_OVL_7F511800_P04_H
#define DUNGEON_OVL_7F511800_P04_H
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "engine/node.h"

/* Color and position retained by the sinking tinted sprite. */
typedef struct TintedSpriteEffectBody {
    /* PAD: Bytes 0x03-0x19, 0x1C-0x3F keep the body layout. Nothing uses them after the node is cleared. */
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

typedef struct AngularOffsetEffectBody {
    /* PAD: Bytes 0x03-0x19, 0x1C-0x1D, 0x22-0x3F keep the body layout. Nothing uses them after the node is cleared. */
    u8 red;
    u8 green;
    u8 blue;
    u8 pad_03[0x17];
    s16 remaining_ticks;
    u8 pad_1C[0x2];
    s16 angle;
    s16 pulse_state;
    u8 pad_22[0x1E];
    s32 center_x;
    s32 center_y;
} AngularOffsetEffectBody;

#include "shared/dungeon_delay_views.h"
struct ObjectNodeHeader;

typedef void (*unicorn_orbit_update_fn)(void *effect, ObjectPosition *position, SpriteFrameState *sprite);

#include "dungeon/effect/sprite/shared_entries.h"
#include "dungeon/effect/sprite/directional_entries.h"
void update_tinted_sprite_effect(TintedSpriteEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite);
void create_tinted_sprite_effect_at(AngularOffsetEffectBody *unused, ObjectPosition *position,
                                    SpriteFrameState *unused_sprite);
void update_orbit_height_and_fade_effect(AngularOffsetEffectBody *effect, ObjectPosition *position,
                                         SpriteFrameState *sprite);
void create_orbiting_tinted_sprite(ActorRecord *unused_body, ObjectPosition *origin, SpriteFrameState *unused_sprite,
                                   ActorRecord *unused_actor, s16 angle, u16 height_offset);

/* Blue component shared by Unicorn’s orbiting sprite and the sparks it emits. */
#define UNICORN_SPARK_BLUE 0x60 /* Keep blue below red and green to give both sprites a yellow tint */

#endif
