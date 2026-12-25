/* WindowModel: the model record of a window, cursor or overlay object (default_window_model_storage is one).
 * init_unit_scale_record fills it, the window, cursor and overlay creators take it as their model, and
 * copy_window_params loads it from a WindowParameters template. draw_linked_sprite_nodes places a root at its
 * node position and a child at translation_x/y/z under the parent's cached matrix, applies
 * RotMatrix(&rotation_x) and ScaleMatrix(scale), caches the result in .matrix, then applies offset_x/y/z
 * after the render rotation. ordering_depth goes to the scratch for the ordering table. unk_00 marks a pool
 * record in use: init_unit_scale_record sets it to 1, find_free_pool_record takes one whose low byte is 0. */
#ifndef ENGINE_WINDOW_MODEL_H
#define ENGINE_WINDOW_MODEL_H

#include "common.h"
#include "engine/graphics/sprite_scratch.h"

typedef struct WindowModel {
    s32 in_use;
    struct WindowModel *parent; /* null for a root, otherwise compose with the parent matrix */
    s16 rotation_x;
    s16 rotation_y;
    s16 rotation_z;
    u8 pad_0E[0x2];
    s32 offset_x;
    s32 offset_y;
    s32 offset_z;
    u8 pad_1C[0x4];
    s32 scale_x;
    s32 scale_y;
    s32 scale_z;
    u8 pad_2C[0x4];
    s32 translation_x;
    s32 translation_y;
    s32 translation_z;
    u8 pad_3C[0x4];
    SpriteLinkedMatrix matrix; /* cached by draw_linked_sprite_nodes before the view rotation */
    s32 ordering_depth;
} WindowModel;

#endif /* ENGINE_WINDOW_MODEL_H */
