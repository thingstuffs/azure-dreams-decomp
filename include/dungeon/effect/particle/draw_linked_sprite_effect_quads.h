#ifndef DUNGEON_OVL_19D2800_H
#define DUNGEON_OVL_19D2800_H
struct ObjectPosition;
struct SpriteFrameState;
#include "modules/dungeon_native_abi.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/effect/sprite.h"

/* Allocated by the directional effect and used by its grid draw and age callbacks. */
typedef struct RadialGridEffectBody {
    /* PAD: The 62 padding bytes preserve body offsets. Source and traces show no use after the node clear. */
    TimedTargetHitSpellBody *owner;
    s16 center_x;
    s16 center_y;
    u8 pad_08[4];
    s16 origin_x;
    s16 origin_y;
    u16 origin_z;
    u8 pad_12[0x36];
    s16 age;
    u8 pad_4A[2];
    s16 initialized;
} RadialGridEffectBody;

void update_earth_shaker_spell(TimedTargetHitSpellBody *effect, ObjectPosition *position);
void advance_radial_grid_age_and_expire(RadialGridEffectBody *body);
s32 draw_fading_radial_effect_grid(RadialGridEffectBody *grid, struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);

void update_player_fragment_emitter(TargetFragmentEmitterBody *effect);
s32 draw_linked_sprite_effect_quads(TargetFragmentEmitterBody *node, struct ObjectPosition *unused_position, struct SpriteFrameState *unused_sprite);
void mark_owner_while_sprite_animates(FragmentSpawningEffectBody *effect, ObjectPosition *unused_position, SpriteFrameState *sprite);

#endif
