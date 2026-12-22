#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "town/map/timed_primitive_body.h"
#include "shared/object_flags.h"
#include "records/Rec_D_80082E80.h"
#include "slus.h"
#include "town/map.h"

/* Fades the primitive and sets completion flags when the countdown expires. */
void fade_timed_primitive(TimedPrimitiveBody *body, struct ObjectPosition *unused_position, SpriteFrameState *sprite) {
    u16 ticks_left;
    u8 brightness;
    advance_sprite_animation_and_textures(sprite);
    brightness = sprite->color.c.r;
    if (brightness != 0) {
        sprite->color.c.r = (brightness - 0x10);
        sprite->color.c.b = (brightness - 0x10);
        sprite->color.c.g = (brightness - 0x10);
    }
    body->ticks_left--;
    if ((s16)body->ticks_left <= 0) {
        NODE_HEADER(body)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}
