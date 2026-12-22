#include "common.h"
#include "dungeon/effect/motion.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/actor/effect.h"

#include "engine/menu.h"

/* Animate object motion and scale, then signal completion. */
void animate_item_drop_effect(ItemDropEffectBody *object, ObjectPosition *motion, SpriteFrameState *display)
{
    s16 state;
    s32 velocity;
    u16 frames_left;
    u16 scale;

    state = object->state;
    switch (state) {
    case 0:
        if (display->flags & SPRITE_OFFSCREEN) {
            object->state = 2;
            return;
        }
        object->frames_left = 12;
        object->state = (u16)((u16)object->state + 1);
    /* fallthrough */
    case 1:
        velocity = motion->velocity_z.v + 0x30000;
        motion->velocity_z.v = velocity;
        motion->z.v += velocity;
        scale = display->scale_x;
        if (scale < 0x1000) {
            display->scale_x = scale + 0x50;
            display->scale_y += 0x50;
        }
        frames_left = object->frames_left - 1;
        object->frames_left = frames_left;
        if ((frames_left << 16) != 0) {
            return;
        }
        motion->velocity_z.v = 0;
        object->state = (u16)((u16)object->state + 1);
        return;
    case 2:
        place_item_at_valid_floor_position(object->grid_x,
                      object->grid_y,
                      (s16)(((u16) motion->z.w.i) - 0x20),
                      item_effect_descriptor,
                      &object->item);
        NODE_MARK_REMOVE(object);
        return;
    }
}
