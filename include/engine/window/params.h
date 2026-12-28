#ifndef ENGINE_WINDOW_PARAMS_H
#define ENGINE_WINDOW_PARAMS_H

#include "common.h"
#include "engine/window/model.h"
#include "shared/vector.h"

struct ScriptController;
struct WindowDrawDescriptor;
struct MessageWindowImage;

/* Each pair is copied as a word. Layout and animation also access its two halves separately. */
typedef SignedPair16 WindowPoint __attribute__((aligned(4)));

typedef struct WindowSize {
    s16 width;
    u16 height;
} __attribute__((aligned(4))) WindowSize;

/* The drawer uses the low bytes of the texture dimensions, modulation and UV offsets. */
typedef struct WindowTextureRect {
    WindowPoint origin;
    WindowSize size;
    WindowPoint page;
    WindowSize texture_size;
    u32 color;
    s16 clut_x;
    s16 clut_y;
    s16 tex_x;
    s16 tex_y;
} TEX_RECT;

/* Body prefix of every node drawn by draw_linked_sprite_nodes (the six 0x11 window and cursor constructors and
 * initialize_town_map_object_state): its first word selects the model, the transform record made by
 * init_unit_scale_record, and its third word is 0 or the node's extra drawer, which the walker calls with the
 * node body. */
typedef struct WindowRenderPrefix {
    WindowModel *model;
    struct MessageWindowImage *image;
    void (*draw_callback)(struct WindowDrawDescriptor *);
} WindowRenderPrefix;

/* The attached window, overlay and map supply this prefix to the same extra draw callback. */
typedef struct WindowDrawDescriptor {
    WindowRenderPrefix render;
    TEX_RECT textured;
    TEX_RECT gradient;
} DRAW_DESC;

/* Window templates have a 0x54-byte stride. The copy resets the two UV offsets in each layer. */
typedef struct WindowParameters {
    s16 ordering_depth;
    u8 pad_02[2];
    s16 offset_x;
    s16 offset_y;
    s16 offset_z;
    u8 pad_0A[2];
    s16 translation_x;
    s16 translation_y;
    s16 translation_z;
    u8 pad_12[2];
    u16 rotation_x;
    u16 rotation_y;
    u16 rotation_z;
    u8 pad_1A[2];
    TEX_RECT textured;
    TEX_RECT gradient;
} WindowParameters;

void copy_window_params(DRAW_DESC *draw, const WindowParameters *source);
void create_default_window_object(struct ScriptController *script_controller);

#endif
