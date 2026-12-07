#include "common.h"
#include "shared/entity.h"
#include "shared/object_links.h"
#include "shared/sprite_frame_state.h"
#include "town/scene/motion.h"
#include "town/data.h"
#include "town/devkit/old_minigame_imports.h"


/* Updates motion and brightness, processes the visual, and marks flagged objects. */
void update_motion_and_brightness(void *object, ObjectPosition *motion, SpriteFrameState *visual) {
    s32 velocity;
    u8 brightness;
    __typeof__(motion->z.v) hoisted_1;

    velocity = motion->velocity_z.v;
    if (velocity != 0) {
        hoisted_1 = motion->z.v;
        motion->z.v = (s32) (hoisted_1 + velocity);
        motion->velocity_z.v = (motion->velocity_z.v + 0x18000);
        brightness = visual->color.c.b - 0x20;
        visual->color.c.b = brightness;
        visual->color.c.g = brightness;
        visual->color.c.r = brightness;
    }
    func_8003EA54(visual);
    if (visual->flags & 0x6000) {
        (*(u16 *)((u8 *)object + -2)) = (u16) (((ObjectStatusPrefix16 *)object)[-1].flags | 0x8000);
        scene_object_flags |= 0x8000;
    }
}
