#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "shared/object_node.h"
#include "slus.h"
#include "dungeon/effect/shade.h"

/* Updates effect motion and fading, marking completion when the timer expires. */
void update_fading_drift_effect(DimmedCopyBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    u8 color;

    body->owner->child_updates += 1;
    body->elapsed_ticks += 1;
    sprite->angle_z += 0x480;
    position->z.v += WORLD_UNITS(-10);
    advance_sprite_animation_and_textures(sprite);

    if (body->elapsed_ticks < 17) {
        color = sprite->color.c.r;
        if (color != 0) {
            sprite->color.c.r = color - 0xC;
        }
        color = sprite->color.c.g;
        if (color != 0) {
            sprite->color.c.g = color - 0xC;
        }
        color = sprite->color.c.b;
        if (color != 0) {
            sprite->color.c.b = color - 0xC;
            return;
        }
        return;
    }

    NODE_MARK_REMOVE(body);
}
