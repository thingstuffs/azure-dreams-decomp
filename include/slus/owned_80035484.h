#ifndef SLUS_OWNED_80035484_H
#define SLUS_OWNED_80035484_H
struct S_800355EC_0;
struct S_80035614_0;
struct ScriptController;

/* Present C interface; historical filename and TU boundary remain inferred. */
#include "common.h"
#include "engine/node/allocation.h"

struct SpriteFrameState;
struct ObjectPosition;



typedef struct S_func_80035484_1 {
    struct S_func_80035484_4 *model;
    s32 unk_04;
    s32 unk_08;
    u8 pad_0C[0x5C];
    void (*initialize)(struct S_80035614_0 *);
    u8 pad_6C[8];
    struct ScriptController *controller;
} S_func_80035484_1;

typedef struct S_func_80035484_4 {
    u8 pad_00[8];
    u16 unk_08;
    u8 pad_0A[6];
    s32 unk_10;
    s32 unk_14;
    u8 pad_18[0x48];
    s32 unk_60;
} S_func_80035484_4;

extern void init_unit_scale_record(void *modelPtr, s32 value);
extern void prepend_embedded_object_node(void *configPtr, void *statePtr);
extern s32 register_node(void *objectPtr, void (*callback)(void));

struct WindowRenderPrefix;
extern s32 draw_linked_sprite_nodes(struct WindowRenderPrefix *first_node, struct ObjectPosition *first_transform, struct SpriteFrameState *first_context);
void invoke_window_object_callback(struct S_800355EC_0 *object, struct ObjectPosition *position, struct SpriteFrameState *sprite);

extern s16 window_variant_model_values[];
extern void *window_variant_render_data[];
extern u8 window_default_render_data[];
extern void *current_window_object;

#endif
