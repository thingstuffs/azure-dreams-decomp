#ifndef DUNGEON_OVL_190081C_H
#define DUNGEON_OVL_190081C_H
#include "dungeon/effect/particle/vertex_transform.h"
#include "common.h"
#include "m2c_compat.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/level.h"
#include "dungeon/item/actor_target.h"
#include "sdk/libgte.h"
#include "sdk/rand.h"
typedef struct Row_818E0800_S_818E0800_7 {
    u8 pad_00[0x4];
    void * unk_04;
} Row_818E0800_S_818E0800_7;   /* page in func_8002401C */

typedef struct Row_818E0800_S_818E0800_14 {
    u16 unk_00;
} Row_818E0800_S_818E0800_14;

/* Updates target-directed movement, spawns particles, and advances the effect state. */

typedef struct SpiralingSpriteEffectBody {
    EntityRec *parent;
    u8 pad04[8];
    SVECTOR origin;
    SVECTOR angles;
    u8 pad1C[0x2C];
    s16 ticks;
    u8 pad4A[2];
    s16 unk_4C;
} SpiralingSpriteEffectBody;

typedef struct {
    u16 x;
    u16 y;
    u16 z;
    u16 pad;
} Row_818E0D94_OutputVector;

/* Advances effect motion and sprite appearance, marking completion after 32 ticks. */
ObjectNodeHeader *allocate_list_node(s32, void *);
void initialize_timed_motion_step(s32, s32);
s32 get_spell_range(s16 entry_index);
#include "dungeon/data.h"
void update_directional_actor_effect(EntityRec *effect_arg, ObjectPosition *motion_arg, SpriteFrameState *actor_state);
void shrink_spiraling_sprite_effect(SpiralingSpriteEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite);
#endif
