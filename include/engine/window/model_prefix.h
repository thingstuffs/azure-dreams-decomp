#ifndef ENGINE_WINDOW_MODEL_PREFIX_H
#define ENGINE_WINDOW_MODEL_PREFIX_H
#include "common.h"
/* The model installed by create_window_object: the creator seeds the members
 * below and the window animation callbacks scroll the unsigned halfword.
 * No complete model extent is claimed. */
typedef struct WindowModelPrefix {
    u8 pad_00[8];
    u16 rotation_x;
    u8 pad_0A[6];
    s32 unk_10;
    s32 unk_14;
    u8 pad_18[0x48];
    s32 unk_60;
} WindowModelPrefix;
#endif
