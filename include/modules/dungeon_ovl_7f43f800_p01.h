#ifndef DUNGEON_OVL_7F43F800_P01_H
#define DUNGEON_OVL_7F43F800_P01_H
#include "common.h"
#include "sdk/libgte.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"




typedef struct T_80170AD0_S_80170AD0_2 {
    u8 pad_00[0x3];
    s8 unk_03;
    u8 pad_04[0x7];
    u8 unk_0B;
} T_80170AD0_S_80170AD0_2;   /* stats in func_80170AD0 */

typedef struct T_80170AD0_S_80170AD0_4 {
    u8 pad_00[0x2];
    u16 unk_02;
    u8 pad_04[0x2];
    u16 unk_06;
    u8 pad_08[0x2];
    u16 unk_0A;
} T_80170AD0_S_80170AD0_4;   /* other in func_80170AD0 */




typedef struct {
    u16 xyz[3];
    u16 pad;
    long long out18;
    s32 out20;
    s32 out24;
} T_80170AD0_StackWork;

extern void advance_sprite_animation_and_textures(void *entity);
extern s8 view_direction_depth_biases[8];
#endif
