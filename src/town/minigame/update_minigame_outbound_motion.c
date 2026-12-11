#include "common.h"
#include "shared/object_flags.h"
#include "engine/text.h"
#include "town/minigame.h"
#include "shared/object_node.h"

typedef struct S_800232F4_0 {
    u16 unk_00;
    s16 unk_02;
    void * unk_04;
    u16 * unk_08;
    void * unk_0C;
    u8 pad_10[0x6];
    s16 unk_16;
} S_800232F4_0;   /* obj in update_minigame_outbound_motion */

typedef struct S_800232F4_1 {
    u8 pad_00[0x5C];
    s16 unk_5C;
} S_800232F4_1;   /* owner in update_minigame_outbound_motion */

/* Updates the display value, then moves the object outward and flags it when out of bounds. */
void update_minigame_outbound_motion(void *object)
{
    S_800232F4_0 *obj;
    S_800232F4_1 *owner;
    s16 state;
    register u16 step;

    obj = object;
    state = ((s16)obj->unk_00);
    owner = obj->unk_0C;

    switch (state) {
    case 0:
    step = *obj->unk_08;
    format_decimal_field_space_padded(step * 100, 5,
                  obj->unk_04 + 4);
    if (owner->unk_5C != 3) {
        return;
    }

    if (obj->unk_16 < 120) {
        obj->unk_02 = -8;
    } else {
        obj->unk_02 = 8;
    }
    obj->unk_00++;
        break;

    case 1:
    obj->unk_16 += obj->unk_02;
    obj->unk_16 += obj->unk_02 >> 2;
    if ((u16)(obj->unk_16 + 8) >= 249) {
        NODE_HEADER(obj)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
        break;
    }
}
