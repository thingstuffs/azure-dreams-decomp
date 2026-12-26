#include "common.h"
#include "town/scene.h"

/* Calls blit_default_rectangle and returns zero. */
s32 blit_default_rectangle_return_zero(struct SceneObjectSet *unused_set, s32 entry_index) {
    blit_default_rectangle();
    return 0;
}
