/* Rec_D_80081FDC: the model record of a window or cursor object (default_window_model_storage is one).
 * init_unit_scale_record fills it; the window, cursor and overlay creators take it as their model.
 * Members without a name are known only by their offset. */
#ifndef REC_D_80081FDC_H
#define REC_D_80081FDC_H

#include "common.h"
#include "engine/graphics/sprite_scratch.h"

typedef struct Rec_D_80081FDC {
    s32 unk_00;
    struct Rec_D_80081FDC *parent; /* null for a root, otherwise compose with the parent matrix */
    s16 rotation_x;
    s16 unk_0A;
    s16 unk_0C;
    u8 pad_0E[0x2];
    s32 unk_10;
    s32 unk_14;
    s32 unk_18;
    u8 pad_1C[0x4];
    s32 unk_20;
    s32 unk_24;
    s32 unk_28;
    u8 pad_2C[0x4];
    s32 unk_30;
    s32 unk_34;
    s32 unk_38;
    u8 pad_3C[0x4];
    SpriteLinkedMatrix matrix; /* cached by draw_linked_sprite_nodes before the view rotation */
    s32 unk_60;
} Rec_D_80081FDC;

#endif
