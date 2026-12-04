#include "common.h"
#include "dungeon/actor/object.h"
#include "dungeon/menu/state.h"
typedef struct S_80025514_0 {
    u8 pad_00[0x10];
    void (*unk_10)(ItemViewBody *);
} S_80025514_0;   /* arg0 in install_mode_gated_callback */

/* Install release_entity_and_flag_removal as the object's update callback. */
void install_mode_gated_callback(S_80025514_0 *object) {
    object->unk_10 = &release_entity_and_flag_removal;
}
