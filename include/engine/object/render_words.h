#ifndef SLUS_RENDER_WORDS_H
#define SLUS_RENDER_WORDS_H

/* Present C interface; historical filename and TU boundary remain inferred. */
#include "common.h"
#include "engine/window/attached_message_window.h"
#include "engine/node/allocation.h"
#include "engine/node/registration.h"
#include "engine/window.h"

struct SpriteFrameState;
struct ObjectPosition;

#include "records/Rec_func_80034F58_arg0.h"






typedef struct S_80035888_6 {
    u8 pad_00[0x2];
    u8 unk_02;
} S_80035888_6;



struct WindowRenderPrefix;
extern void func_80037714(void);

extern u8 attached_node_default_parameters[12];
extern s16 attached_node_variant_data[];
extern u8 attached_node_default_render_data[12];

/* Initializes a list node with callbacks, attached objects, and rendering state. */


#endif
