#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/actor.h"
#include "dungeon/effect/mesh.h"

typedef struct S_800251E8_1 {
    u8 pad_00[0x1A];
    u16 unk_1A;
} S_800251E8_1;   /* linked in func_800251E8 */

/* Advances the object's timed state and updates its 30 entries. */
void update_timed_particle_arrays(ShadedVertexStripRecord *object)
{
    S_800251E8_1 *linked;
    s32 state;
    s32 entry_index;
    u16 accumulated_value;
    u16 increment;
    u16 counter;
    s32 signed_value;
    s32 adjusted_value;

    linked = *(S_800251E8_1 **)&object->unk_00;
    linked->unk_1A++;
    object->index++;
    state = object->type;
    switch (state) {
    case 0:
        object->add -= 0xC0;
        if (object->index < 8) {
            break;
        }
        object->index = 0;
        object->type++;
        break;
    case 1:
        if (object->index < 12) {
            break;
        }
        object->index = 0;
        object->type++;
        break;
    case 2:
        if (object->index < 4) {
            break;
        }
        object->index = 0;
        object->type++;
        break;
    case 3:
        if (object->index < 8) {
            break;
        }
        object->index = 0;
        object->type++;
        break;
    case 4:
        NODE_HEADER(object)->flags |= 0x8000;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;
    }

    entry_index = 0;

    do {
        accumulated_value = (u16)object->angle[entry_index];
        increment = (u16)object->add;
        counter = (u16)object->radius[entry_index];
        counter++;
        object->angle[entry_index] = accumulated_value + increment;
        counter += entry_index / 6;
        object->radius[entry_index] = counter;
        if (entry_index >= 6) {
            signed_value = object->height[entry_index];
            if (entry_index < 24) {
                adjusted_value = signed_value + 5;
                adjusted_value -= entry_index;
            } else {
                adjusted_value = signed_value - 19;
            }
            object->height[entry_index] = adjusted_value;
        }
        entry_index++;
    } while (entry_index < 30);

    return;
}
