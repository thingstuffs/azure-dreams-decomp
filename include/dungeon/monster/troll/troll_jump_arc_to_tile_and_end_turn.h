#ifndef DUNGEON_OVL_7F469800_P04_H
#define DUNGEON_OVL_7F469800_P04_H
#include "common.h"
#include "dungeon/actor.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"
#include "dungeon/item.h"
#include "sdk/libgte.h"

typedef struct T_8017406C_S_8017406C_0 {
    u8 pad_00[0x8C];
    void * unk_8C;
    s32 unk_90;
    u8 pad_94[0x2];
    u16 unk_96;
    u16 unk_98;
    u8 pad_9A[0x1];
    u8 unk_9B;
    u8 pad_9C[0x4];
    s32 unk_A0;
} T_8017406C_S_8017406C_0;   /* arg0 in func_8017406C */







void troll_jump_arc_to_tile_and_end_turn(ActorRecord *animation, ObjectPosition *motion, SpriteFrameState *tile, ActorRecord *actor);
#include "dungeon/monster/troll.h"
#endif
