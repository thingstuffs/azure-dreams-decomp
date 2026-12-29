#include "common.h"
#include "dungeon/effect/motion.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "dungeon/actor/effect.h"

#include "engine/menu.h"

/* Animate the item rising, falling and growing for 12 ticks unless it starts off screen. Then try to place it on
 * the floor. */
void animate_item_drop_effect(ItemDropEffectBody *body, ObjectPosition *motion, SpriteFrameState *display)
{
    s32 velocity;
    u16 scale;

    switch (body->state) {
    case 0:
        if (display->flags & SPRITE_OFFSCREEN) {
            body->state = 2;
            return;
        }
        body->frames_left = 12;
        body->state++;
    /* fallthrough */
    case 1:
        velocity = motion->velocity_z.v + 0x30000;
        motion->velocity_z.v = velocity;
        motion->z.v += velocity;
        scale = display->scale_x;
        if (scale < ONE) {
            display->scale_x = scale + 0x50;
            display->scale_y += 0x50;
        }
        body->frames_left--;
        if (body->frames_left != 0) {
            return;
        }
        motion->velocity_z.v = 0;
        body->state++;
        return;
    case 2:
        place_item_at_valid_floor_position(body->grid_x,
                      body->grid_y,
                      motion->z.w.i - 0x20,
                      item_effect_descriptor,
                      &body->item);
        NODE_MARK_REMOVE(body);
        return;
    }
}
