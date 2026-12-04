#include "shared/sprite_frame_state.h"
#include "common.h"
#include "m2c_compat.h"
#include "shared/dungeon_moving_views.h"
#include "sdk/libgte.h"
#include "dungeon/actor/state.h"


typedef struct S_800B0654_0 {
    u8 pad_00[0x28];
    u16 unk_28;
    u16 unk_2A;
    u16 unk_2C;
    u8 pad_2E[0x92];
    s32 unk_C0;
} S_800B0654_0;   /* arg2 in project_position_to_screen */

   /* arg0 in project_position_to_screen */


/* Copy three source values into the destination state and store the adjusted calculation result. */
void project_position_to_screen(ObjectPosition *sourceValues, SpriteFrameState *resultAdjustment, void *destinationState_arg) {
    S_800B0654_0 *destinationState = destinationState_arg;

    destinationState->unk_28 = (u16) sourceValues->x.w.i;
    destinationState->unk_2A = (u16) sourceValues->y.w.i;
    destinationState->unk_2C = (u16) sourceValues->z.w.i;
    destinationState->unk_C0 = (s32) (RotTransPers(destinationState_arg + 0x28, destinationState_arg + 0xB8,
        destinationState_arg + 0x90, destinationState_arg + 0x94) + resultAdjustment->frame_index);
}
