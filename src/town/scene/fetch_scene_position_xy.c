#include "common.h"
#include "shared/record_ptrs.h"
#include "town/scene.h"
#include "shared/town_root.h"

typedef struct S_func_8001A854_0 {
    Rec_D_80016000 *root;
} S_func_8001A854_0;


typedef struct S_func_8001A854_4 {
    u16 unk_00;
    u16 unk_02;
} S_func_8001A854_4;


/* Calls the state handler and copies two state values to the output. */
void fetch_scene_position_xy(S_func_8001A854_4 *output, s32 handler_arg) {
    town_scene_root->services->callback_258(handler_arg);
    output->unk_00 = ((S_func_8001A854_0 *)&town_scene_root)->root->position->x;
    output->unk_02 = town_scene_root->position->y;
}
