#ifndef SLUS_OWNED_80035484_H
#define SLUS_OWNED_80035484_H
struct S_800355EC_0;
struct ScriptController;

/* Present C interface; historical filename and TU boundary remain inferred. */
#include "common.h"
#include "engine/node/allocation.h"
#include "engine/object.h"

extern s32 register_node(void *objectPtr, void (*callback)(void));

extern s16 window_variant_model_values[];
extern void *window_variant_render_data[];
extern u8 window_default_render_data[];

#endif
