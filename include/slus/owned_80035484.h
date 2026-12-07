#ifndef SLUS_OWNED_80035484_H
#define SLUS_OWNED_80035484_H
struct S_800355EC_0;
struct ScriptController;

/* Present C interface; historical filename and TU boundary remain inferred. */
#include "common.h"
#include "engine/node/allocation.h"
#include "records/Rec_D_80081FDC.h"

struct SpriteFrameState;
struct ObjectPosition;



extern void init_unit_scale_record(void *modelPtr, s32 value);
extern void prepend_embedded_object_node(void *configPtr, void *statePtr);
extern s32 register_node(void *objectPtr, void (*callback)(void));

struct WindowRenderPrefix;
extern s32 draw_linked_sprite_nodes(struct WindowRenderPrefix *first_node, struct ObjectPosition *first_transform, struct SpriteFrameState *first_context);

extern s16 window_variant_model_values[];
extern void *window_variant_render_data[];
extern u8 window_default_render_data[];
extern void *current_window_object;

#endif
