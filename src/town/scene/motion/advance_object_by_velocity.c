#include "common.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "town/data.h"
#include "town/devkit/old_minigame_imports.h"

/* Advance position by velocity, update the object, and propagate its status flags. */
void advance_object_by_velocity(void *body, ObjectPosition *movement, SpriteFrameState *sprite) {
    movement->x.v += movement->velocity_x.v;
    movement->y.v += movement->velocity_y.v;
    movement->z.v += movement->velocity_z.v;
    func_8003EA54(sprite);
    if (sprite->flags & SPRITE_ANIM_DONE) {
        u16 *flags = &NODE_HEADER(body)->flags;
        *flags |= 0x8000;
        scene_object_flags |= 0x8000;
    }
}
