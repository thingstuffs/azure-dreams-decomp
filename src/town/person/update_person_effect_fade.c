#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "town/person/offset_effect_body.h"
#include "shared/object_flags.h"
#include "slus.h"
#include "town/person.h"

/* Update effect motion, fade its brightness, and mark it expired when its timer ends. */
void update_person_effect_fade(PersonOffsetEffectBody *body, ObjectPosition *position, SpriteFrameState *sprite) {
    u8 brightness;

    position->velocity_z.v += body->vertical_acceleration << 11;
    body->vertical_acceleration++;
    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
    position->z.v += position->velocity_z.v;
    advance_sprite_animation_and_textures(sprite);
    brightness = sprite->color.c.r;
    if (brightness != 0) {
        brightness -= 0x10;
        sprite->color.c.r = brightness;
        sprite->color.c.b = brightness;
        sprite->color.c.g = brightness;
    }
    body->ticks_left--;
    if (body->ticks_left <= 0) {
        NODE_MARK_REMOVE(body);
    }
}
